using System;
using System.IO;
using System.Text;

namespace HttpDownloader
{
    public class UrlInfo
    {
        public string OriginalUrl { get; }
        public string Host { get; }
        public int Port { get; }
        public string Path { get; }
        public string OutputFileName { get; }

        public UrlInfo(string url, string outputFileName)
        {
            OriginalUrl = url;
            OutputFileName = outputFileName;

            Uri uri = new Uri(url);
            Host = uri.Host;
            Port = uri.Port > 0 ? uri.Port : 80;
            Path = string.IsNullOrEmpty(uri.PathAndQuery) ? "/" : uri.PathAndQuery;
        }

        public byte[] BuildGetRequestBytes()
        {
            string request = $"GET {Path} HTTP/1.1\r\n" +
                             $"Host: {Host}\r\n" +
                             $"Connection: close\r\n\r\n";
            return Encoding.ASCII.GetBytes(request);
        }
    }

    public static class HttpParserHelper
    {
        public static int ParseContentLength(string headersBlock)
        {
            string[] lines = headersBlock.Split(new[] { "\r\n" }, StringSplitOptions.RemoveEmptyEntries);
            foreach (string line in lines)
            {
                if (line.StartsWith("Content-Length:", StringComparison.OrdinalIgnoreCase))
                {
                    string valuePart = line.Substring("Content-Length:".Length).Trim();
                    if (int.TryParse(valuePart, out int length))
                    {
                        return length;
                    }
                }
            }
            return -1; 
        }
    }
}