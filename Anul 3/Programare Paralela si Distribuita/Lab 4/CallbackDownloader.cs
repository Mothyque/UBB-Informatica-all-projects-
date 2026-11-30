using System;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;

namespace HttpDownloader
{
    public class CallbackDownloader
    {
        private enum State
        {
            ReadingHeaders,
            ReadingBody
        }

        private readonly UrlInfo _urlInfo;
        private readonly Socket _socket;
        private readonly byte[] _buffer = new byte[4096];
        private readonly TaskCompletionSource<bool> _tcs = new TaskCompletionSource<bool>();

        private State _state = State.ReadingHeaders;
        private readonly StringBuilder _headerBuilder = new StringBuilder();
        private FileStream? _fileStream;

        private int _contentLength = -1;
        private int _bodyBytesReceived = 0;

        private CallbackDownloader(UrlInfo urlInfo)
        {
            _urlInfo = urlInfo;
            _socket = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
        }

        public static Task DownloadAsync(UrlInfo urlInfo)
        {
            var downloader = new CallbackDownloader(urlInfo);
            downloader.Start();
            return downloader._tcs.Task;
        }

        private void Start()
        {
            try
            {
                IPHostEntry hostEntry = Dns.GetHostEntry(_urlInfo.Host);
                IPAddress ipAddress = Array.Find(hostEntry.AddressList, a => a.AddressFamily == AddressFamily.InterNetwork)
                    ?? throw new Exception($"Nu s-a gasit o adresa IPv4 pentru {_urlInfo.Host}");
                IPEndPoint endPoint = new IPEndPoint(ipAddress, _urlInfo.Port);

                Console.WriteLine($"[Callback] Conectare la {_urlInfo.Host} ({_urlInfo.OutputFileName})...");
                _socket.BeginConnect(endPoint, OnConnected, null);
            }
            catch (Exception ex)
            {
                CleanupAndFail(ex);
            }
        }

        private void OnConnected(IAsyncResult ar)
        {
            try
            {
                _socket.EndConnect(ar);
                byte[] requestBytes = _urlInfo.BuildGetRequestBytes();
                _socket.BeginSend(requestBytes, 0, requestBytes.Length, SocketFlags.None, OnSent, null);
            }
            catch (Exception ex)
            {
                CleanupAndFail(ex);
            }
        }

        private void OnSent(IAsyncResult ar)
        {
            try
            {
                _socket.EndSend(ar);
                _fileStream = new FileStream(_urlInfo.OutputFileName, FileMode.Create, FileAccess.Write, FileShare.None);
                _socket.BeginReceive(_buffer, 0, _buffer.Length, SocketFlags.None, OnReceived, null);
            }
            catch (Exception ex)
            {
                CleanupAndFail(ex);
            }
        }

        private void OnReceived(IAsyncResult ar)
        {
            try
            {
                int bytesRead = _socket.EndReceive(ar);
                if (bytesRead == 0)
                {
                    FinishSuccess();
                    return;
                }

                ProcessReceivedChunk(bytesRead);
            }
            catch (Exception ex)
            {
                CleanupAndFail(ex);
            }
        }

        private void ProcessReceivedChunk(int bytesRead)
        {
            if (_state == State.ReadingHeaders)
            {
                string chunkText = Encoding.ASCII.GetString(_buffer, 0, bytesRead);
                int prevLen = _headerBuilder.Length;
                _headerBuilder.Append(chunkText);

                string fullHeaderSearch = _headerBuilder.ToString();
                int headerEndIndex = fullHeaderSearch.IndexOf("\r\n\r\n", StringComparison.Ordinal);

                if (headerEndIndex != -1)
                {
                    string headersOnly = fullHeaderSearch.Substring(0, headerEndIndex);
                    _contentLength = HttpParserHelper.ParseContentLength(headersOnly);
                    Console.WriteLine($"[Callback] {_urlInfo.OutputFileName} -> Content-Length: {_contentLength} bytes");

                    int headerBytesInCurrentChunk = (headerEndIndex + 4) - prevLen;
                    int bodyBytesInCurrentChunk = bytesRead - headerBytesInCurrentChunk;

                    _state = State.ReadingBody;

                    if (bodyBytesInCurrentChunk > 0)
                    {
                        _fileStream!.Write(_buffer, headerBytesInCurrentChunk, bodyBytesInCurrentChunk);
                        _bodyBytesReceived += bodyBytesInCurrentChunk;
                    }

                    if (_contentLength >= 0 && _bodyBytesReceived >= _contentLength)
                    {
                        FinishSuccess();
                        return;
                    }
                }
            }
            else if (_state == State.ReadingBody)
            {
                int bytesToWrite = bytesRead;
                if (_contentLength >= 0 && _bodyBytesReceived + bytesRead > _contentLength)
                {
                    bytesToWrite = _contentLength - _bodyBytesReceived;
                }

                _fileStream!.Write(_buffer, 0, bytesToWrite);
                _bodyBytesReceived += bytesToWrite;

                if (_contentLength >= 0 && _bodyBytesReceived >= _contentLength)
                {
                    FinishSuccess();
                    return;
                }
            }

            _socket.BeginReceive(_buffer, 0, _buffer.Length, SocketFlags.None, OnReceived, null);
        }

        private void FinishSuccess()
        {
            Console.WriteLine($"[Callback] Finalizat: {_urlInfo.OutputFileName} ({_bodyBytesReceived} bytes salvati)");
            _fileStream?.Dispose();
            _socket?.Close();
            _tcs.TrySetResult(true);
        }

        private void CleanupAndFail(Exception ex)
        {
            Console.WriteLine($"[Callback] Eroare la {_urlInfo.OutputFileName}: {ex.Message}");
            _fileStream?.Dispose();
            _socket?.Close();
            _tcs.TrySetException(ex);
        }
    }
}