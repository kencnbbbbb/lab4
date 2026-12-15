using System.Diagnostics;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Configs;
using BenchmarkDotNet.Jobs;
using BenchmarkDotNet.Running;

// Измеряем законченный запуск настоящего C++/Go процесса, без компиляции.
// Внешнее время содержит запуск ОС, генерацию, алгоритм, проверку и вывод.
public class NativeBench
{
    [Params("cpp", "go")] public string Backend { get; set; } = "cpp";
    [Params("Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor")]
    public string Primitive { get; set; } = "Mutex";

    [Benchmark]
    public int RunNative()
    {
        string root = Environment.GetEnvironmentVariable("LAB4_ROOT")
            ?? throw new InvalidOperationException("Запустите dotnet/run.sh из папки проекта");
        var info = new ProcessStartInfo(Path.Combine(root, "bin", "lab4_" + Backend))
        {
            UseShellExecute = false, RedirectStandardOutput = true, RedirectStandardError = true
        };
        info.ArgumentList.Add("--kernel"); info.ArgumentList.Add(Primitive);
        using var process = Process.Start(info) ?? throw new Exception("Процесс не запущен");
        // В этом режиме вывод строго ограничен одной короткой строкой.
        if (!process.WaitForExit(30000))
        {
            process.Kill(entireProcessTree: true); throw new TimeoutException("30 секунд");
        }
        string output = process.StandardOutput.ReadToEnd();
        string error = process.StandardError.ReadToEnd();
        if (process.ExitCode != 0 || !output.StartsWith("OK events=4000 "))
            throw new Exception("Ошибка проверки дочернего процесса: " + output + error);
        return output.Length;
    }
}
public static class Program
{
    public static void Main(string[] args)
    {
        if (args.Contains("--stopwatch"))
        {
            Console.WriteLine("Stopwatch: complete process; 4 workers x 1000 symbols; 1 warmup + 5 samples");
            Console.WriteLine("BACKEND MODE MEDIAN_MS MIN_MS MAX_MS");
            foreach (string backend in new[] { "cpp", "go" })
            foreach (string mode in new[] { "Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor" })
            {
                var test = new NativeBench { Backend = backend, Primitive = mode }; test.RunNative();
                var times = new double[5];
                for (int i = 0; i < times.Length; ++i)
                {
                    var clock = Stopwatch.StartNew(); test.RunNative(); clock.Stop();
                    times[i] = clock.Elapsed.TotalMilliseconds;
                }
                Array.Sort(times);
                Console.WriteLine(FormattableString.Invariant($"{backend} {mode} {times[2]:F6} {times[0]:F6} {times[^1]:F6}"));
            }
        }
        else
        {
            // Короткое учебное исследование; длинные измерения можно задать изменением Job.
            var config = DefaultConfig.Instance.AddJob(Job.InProcess
                .WithWarmupCount(1).WithIterationCount(5).WithInvocationCount(4)
                .WithUnrollFactor(1).WithEvaluateOverhead(false));
            BenchmarkSwitcher.FromAssembly(typeof(Program).Assembly).Run(args, config);
        }
    }
}
