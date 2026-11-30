using System;
using System.Net;
using System.Net.Sockets;
using System.Threading.Tasks;

namespace HttpDownloader
{
    public static class SocketTaskExtensions
    {
        public static Task ConnectTaskAsync(this Socket socket, EndPoint endPoint)
        {
            var tcs = new TaskCompletionSource<bool>();
            socket.BeginConnect(endPoint, ar =>
            {
                try
                {
                    socket.EndConnect(ar);
                    tcs.SetResult(true);
                }
                catch (Exception ex)
                {
                    tcs.SetException(ex);
                }
            }, null);
            return tcs.Task;
        }

        public static Task<int> SendTaskAsync(this Socket socket, byte[] buffer, int offset, int size)
        {
            var tcs = new TaskCompletionSource<int>();
            socket.BeginSend(buffer, offset, size, SocketFlags.None, ar =>
            {
                try
                {
                    int bytesSent = socket.EndSend(ar);
                    tcs.SetResult(bytesSent);
                }
                catch (Exception ex)
                {
                    tcs.SetException(ex);
                }
            }, null);
            return tcs.Task;
        }

        public static Task<int> ReceiveTaskAsync(this Socket socket, byte[] buffer, int offset, int size)
        {
            var tcs = new TaskCompletionSource<int>();
            socket.BeginReceive(buffer, offset, size, SocketFlags.None, ar =>
            {
                try
                {
                    int bytesRead = socket.EndReceive(ar);
                    tcs.SetResult(bytesRead);
                }
                catch (Exception ex)
                {
                    tcs.SetException(ex);
                }
            }, null);
            return tcs.Task;
        }
    }
}