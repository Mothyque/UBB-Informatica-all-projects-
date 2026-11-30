using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Threading.Tasks;

namespace HttpDownloader
{
    class Program
    {
        static void Main(string[] args)
        {
            List<UrlInfo> urls = new List<UrlInfo>
            {
                new UrlInfo("http://example.com/", "download_1_example.html"),
                new UrlInfo("http://info.cern.ch/", "download_2_cern.html"),
                new UrlInfo("http://www.columbia.edu/~fdc/sample.html", "download_3_columbia.html")
            };

            Console.WriteLine("=== HTTP Parallel Downloader (Raw Sockets) ===");
            Console.WriteLine("Alege metoda de executie:");
            Console.WriteLine("  1 - Event-driven Callbacks (Begin/End)");
            Console.WriteLine("  2 - Tasks + ContinueWith() (Bonus)");
            Console.WriteLine("  3 - Async / Await");
            Console.Write("Optiune (1/2/3): ");

            string? choice = Console.ReadLine()?.Trim();
            Console.WriteLine();

            Stopwatch sw = Stopwatch.StartNew();
            List<Task> downloadTasks = new List<Task>();

            foreach (var url in urls)
            {
                switch (choice)
                {
                    case "1":
                        downloadTasks.Add(CallbackDownloader.DownloadAsync(url));
                        break;
                    case "2":
                        downloadTasks.Add(TaskContinueWithDownloader.DownloadAsync(url));
                        break;
                    case "3":
                        downloadTasks.Add(AsyncAwaitDownloader.DownloadAsync(url));
                        break;
                    default:
                        Console.WriteLine("Optiune invalida. Rulam implicit varianta 3 (Async/Await).");
                        downloadTasks.Add(AsyncAwaitDownloader.DownloadAsync(url));
                        break;
                }
            }

            try
            {
                Task.WaitAll(downloadTasks.ToArray());
                sw.Stop();
                Console.WriteLine($"\nToate cele {urls.Count} fisiere au fost descarcate simultan in {sw.ElapsedMilliseconds} ms!");
            }
            catch (AggregateException ae)
            {
                sw.Stop();
                Console.WriteLine("\nA aparut o eroare la una dintre descarcari:");
                foreach (var ex in ae.InnerExceptions)
                {
                    Console.WriteLine($" - {ex.Message}");
                }
            }
        }
    }
}