using System;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;

namespace HttpDownloader
{
    public static class TaskHelper
    {
        private static void AuxLoop<R>(Func<R, bool> loopingPredicate, Func<R, Task<R>> loopFunc, R start, TaskCompletionSource<R> ret)
        {
            if (!loopingPredicate(start))
            {
                ret.SetResult(start);
                return;
            }

            Task<R> tmpResFuture = loopFunc(start);
            tmpResFuture.ContinueWith(v =>
            {
                if (v.IsFaulted && v.Exception != null)
                {
                    ret.SetException(v.Exception.InnerExceptions);
                }
                else
                {
                    AuxLoop(loopingPredicate, loopFunc, v.Result, ret);
                }
            });
        }

        public static Task<R> ExecuteAsyncLoop<R>(Func<R, bool> loopingPredicate, Func<R, Task<R>> loopFunc, R start)
        {
            var ret = new TaskCompletionSource<R>();
            AuxLoop(loopingPredicate, loopFunc, start, ret);
            return ret.Task;
        }
    }

    public class TaskContinueWithDownloader
    {
        private readonly UrlInfo _urlInfo;
        private readonly Socket _socket;
        private readonly byte[] _buffer = new byte[4096];
        private readonly StringBuilder _headerBuilder = new StringBuilder();
        private FileStream? _fileStream;

        private int _contentLength = -1;
        private int _bodyBytesReceived = 0;

        private TaskContinueWithDownloader(UrlInfo urlInfo)
        {
            _urlInfo = urlInfo;
            _socket = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
        }

        public static Task DownloadAsync(UrlInfo urlInfo)
        {
            var downloader = new TaskContinueWithDownloader(urlInfo);
            return downloader.Run();
        }

        private Task Run()
        {
            IPHostEntry hostEntry = Dns.GetHostEntry(_urlInfo.Host);
            IPAddress ipAddress = Array.Find(hostEntry.AddressList, a => a.AddressFamily == AddressFamily.InterNetwork)
                ?? throw new Exception($"Nu s-a gasit o adresa IPv4 pentru {_urlInfo.Host}");
            IPEndPoint endPoint = new IPEndPoint(ipAddress, _urlInfo.Port);

            Console.WriteLine($"[ContinueWith] Conectare la {_urlInfo.Host} ({_urlInfo.OutputFileName})...");

            return _socket.ConnectTaskAsync(endPoint)
                .ContinueWith(t =>
                {
                    if (t.IsFaulted) throw t.Exception!.InnerException!;
                    byte[] requestBytes = _urlInfo.BuildGetRequestBytes();
                    return _socket.SendTaskAsync(requestBytes, 0, requestBytes.Length);
                }).Unwrap()
                .ContinueWith(t =>
                {
                    if (t.IsFaulted) throw t.Exception!.InnerException!;
                    _fileStream = new FileStream(_urlInfo.OutputFileName, FileMode.Create, FileAccess.Write, FileShare.None);

                    return TaskHelper.ExecuteAsyncLoop(
                        headersDone => !headersDone,
                        _ => ReadHeaderChunkAsync(),
                        false
                    );
                }).Unwrap()
                .ContinueWith(t =>
                {
                    if (t.IsFaulted) throw t.Exception!.InnerException!;

                    return TaskHelper.ExecuteAsyncLoop(
                        bodyDone => !bodyDone,
                        _ => ReadBodyChunkAsync(),
                        IsBodyComplete()
                    );
                }).Unwrap()
                .ContinueWith(t =>
                {
                    _fileStream?.Dispose();
                    _socket?.Close();

                    if (t.IsFaulted)
                    {
                        Console.WriteLine($"[ContinueWith] Eroare la {_urlInfo.OutputFileName}: {t.Exception?.InnerException?.Message}");
                        throw t.Exception!.InnerException!;
                    }

                    Console.WriteLine($"[ContinueWith] Finalizat: {_urlInfo.OutputFileName} ({_bodyBytesReceived} bytes salvati)");
                });
        }

        private Task<bool> ReadHeaderChunkAsync()
        {
            return _socket.ReceiveTaskAsync(_buffer, 0, _buffer.Length)
                .ContinueWith(t =>
                {
                    int bytesRead = t.Result;
                    if (bytesRead == 0)
                    {
                        return true;
                    }

                    string chunkText = Encoding.ASCII.GetString(_buffer, 0, bytesRead);
                    int prevLen = _headerBuilder.Length;
                    _headerBuilder.Append(chunkText);

                    string fullHeaderSearch = _headerBuilder.ToString();
                    int headerEndIndex = fullHeaderSearch.IndexOf("\r\n\r\n", StringComparison.Ordinal);

                    if (headerEndIndex != -1)
                    {
                        string headersOnly = fullHeaderSearch.Substring(0, headerEndIndex);
                        _contentLength = HttpParserHelper.ParseContentLength(headersOnly);
                        Console.WriteLine($"[ContinueWith] {_urlInfo.OutputFileName} -> Content-Length: {_contentLength} bytes");

                        int headerBytesInCurrentChunk = (headerEndIndex + 4) - prevLen;
                        int bodyBytesInCurrentChunk = bytesRead - headerBytesInCurrentChunk;

                        if (bodyBytesInCurrentChunk > 0)
                        {
                            _fileStream!.Write(_buffer, headerBytesInCurrentChunk, bodyBytesInCurrentChunk);
                            _bodyBytesReceived += bodyBytesInCurrentChunk;
                        }

                        return true;
                    }

                    return false;
                });
        }

        private Task<bool> ReadBodyChunkAsync()
        {
            if (IsBodyComplete())
            {
                return Task.FromResult(true);
            }

            return _socket.ReceiveTaskAsync(_buffer, 0, _buffer.Length)
                .ContinueWith(t =>
                {
                    int bytesRead = t.Result;
                    if (bytesRead == 0)
                    {
                        return true;
                    }

                    int bytesToWrite = bytesRead;
                    if (_contentLength >= 0 && _bodyBytesReceived + bytesRead > _contentLength)
                    {
                        bytesToWrite = _contentLength - _bodyBytesReceived;
                    }

                    _fileStream!.Write(_buffer, 0, bytesToWrite);
                    _bodyBytesReceived += bytesToWrite;

                    return IsBodyComplete();
                });
        }

        private bool IsBodyComplete()
        {
            return _contentLength >= 0 && _bodyBytesReceived >= _contentLength;
        }
    }
}