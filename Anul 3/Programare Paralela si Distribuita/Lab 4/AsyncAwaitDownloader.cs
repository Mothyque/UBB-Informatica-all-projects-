using System;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;

namespace HttpDownloader
{
    public class AsyncAwaitDownloader
    {
        public static async Task DownloadAsync(UrlInfo urlInfo)
        {
            using (Socket socket = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp))
            {
                try
                {
                    IPHostEntry hostEntry = await Dns.GetHostEntryAsync(urlInfo.Host);
                    IPAddress ipAddress = Array.Find(hostEntry.AddressList, a => a.AddressFamily == AddressFamily.InterNetwork)
                        ?? throw new Exception($"Nu s-a gasit o adresa IPv4 pentru {urlInfo.Host}");
                    IPEndPoint endPoint = new IPEndPoint(ipAddress, urlInfo.Port);

                    Console.WriteLine($"[Async/Await] Conectare la {urlInfo.Host} ({urlInfo.OutputFileName})...");
                    await socket.ConnectTaskAsync(endPoint);

                    byte[] requestBytes = urlInfo.BuildGetRequestBytes();
                    await socket.SendTaskAsync(requestBytes, 0, requestBytes.Length);

                    byte[] buffer = new byte[4096];
                    StringBuilder headerBuilder = new StringBuilder();
                    int contentLength = -1;
                    int bodyBytesReceived = 0;

                    using (FileStream fileStream = new FileStream(urlInfo.OutputFileName, FileMode.Create, FileAccess.Write, FileShare.None))
                    {
                        while (true)
                        {
                            int bytesRead = await socket.ReceiveTaskAsync(buffer, 0, buffer.Length);
                            if (bytesRead == 0)
                            {
                                break;
                            }

                            string chunkText = Encoding.ASCII.GetString(buffer, 0, bytesRead);
                            int prevLen = headerBuilder.Length;
                            headerBuilder.Append(chunkText);

                            string fullHeaderSearch = headerBuilder.ToString();
                            int headerEndIndex = fullHeaderSearch.IndexOf("\r\n\r\n", StringComparison.Ordinal);

                            if (headerEndIndex != -1)
                            {
                                string headersOnly = fullHeaderSearch.Substring(0, headerEndIndex);
                                contentLength = HttpParserHelper.ParseContentLength(headersOnly);
                                Console.WriteLine($"[Async/Await] {urlInfo.OutputFileName} -> Content-Length: {contentLength} bytes");

                                int headerBytesInCurrentChunk = (headerEndIndex + 4) - prevLen;
                                int bodyBytesInCurrentChunk = bytesRead - headerBytesInCurrentChunk;

                                if (bodyBytesInCurrentChunk > 0)
                                {
                                    await fileStream.WriteAsync(buffer, headerBytesInCurrentChunk, bodyBytesInCurrentChunk);
                                    bodyBytesReceived += bodyBytesInCurrentChunk;
                                }
                                break;
                            }
                        }

                        while (contentLength < 0 || bodyBytesReceived < contentLength)
                        {
                            int bytesRead = await socket.ReceiveTaskAsync(buffer, 0, buffer.Length);
                            if (bytesRead == 0)
                            {
                                break;
                            }

                            int bytesToWrite = bytesRead;
                            if (contentLength >= 0 && bodyBytesReceived + bytesRead > contentLength)
                            {
                                bytesToWrite = contentLength - bodyBytesReceived;
                            }

                            await fileStream.WriteAsync(buffer, 0, bytesToWrite);
                            bodyBytesReceived += bytesToWrite;
                        }
                    }

                    Console.WriteLine($"[Async/Await] Finalizat: {urlInfo.OutputFileName} ({bodyBytesReceived} bytes salvati)");
                }
                catch (Exception ex)
                {
                    Console.WriteLine($"[Async/Await] Eroare la {urlInfo.OutputFileName}: {ex.Message}");
                    throw;
                }
            }
        }
    }
}