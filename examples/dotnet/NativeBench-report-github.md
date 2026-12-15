```

BenchmarkDotNet v0.15.8, macOS Tahoe 26.6.2 (25G83) [Darwin 25.6.0]
Apple M4, 1 CPU, 10 logical and 10 physical cores
.NET SDK 9.0.306
  [Host] : .NET 9.0.10 (9.0.10, 9.0.1025.47515), Arm64 RyuJIT armv8.0-a

Job=InProcess  EvaluateOverhead=False  Toolchain=InProcessEmitToolchain  
InvocationCount=4  IterationCount=5  UnrollFactor=1  
WarmupCount=1  

```
| Method    | Backend | Primitive | Mean     | Error     | StdDev   |
|---------- |-------- |---------- |---------:|----------:|---------:|
| **RunNative** | **cpp**     | **Barrier**   | **66.09 ms** | **13.084 ms** | **3.398 ms** |
| **RunNative** | **cpp**     | **Monitor**   | **30.03 ms** |  **1.234 ms** | **0.191 ms** |
| **RunNative** | **cpp**     | **Mutex**     | **31.12 ms** |  **7.429 ms** | **1.929 ms** |
| **RunNative** | **cpp**     | **Semaphore** | **37.64 ms** |  **4.591 ms** | **1.192 ms** |
| **RunNative** | **cpp**     | **SpinLock**  | **36.26 ms** |  **9.113 ms** | **1.410 ms** |
| **RunNative** | **cpp**     | **SpinWait**  | **34.01 ms** |  **6.927 ms** | **1.072 ms** |
| **RunNative** | **go**      | **Barrier**   | **32.45 ms** |  **0.379 ms** | **0.059 ms** |
| **RunNative** | **go**      | **Monitor**   | **28.73 ms** |  **1.314 ms** | **0.341 ms** |
| **RunNative** | **go**      | **Mutex**     | **30.07 ms** |  **1.431 ms** | **0.372 ms** |
| **RunNative** | **go**      | **Semaphore** | **31.20 ms** |  **0.922 ms** | **0.143 ms** |
| **RunNative** | **go**      | **SpinLock**  | **36.93 ms** |  **8.067 ms** | **2.095 ms** |
| **RunNative** | **go**      | **SpinWait**  | **30.28 ms** |  **1.712 ms** | **0.265 ms** |
