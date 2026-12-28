// Worker counts and serial execution for the task lanes.

#include "Threading/TaskLaneSettings.h"

ConsoleVariable<std::uint32_t> CVarTaskFrameCriticalWorkerCount{"r.Tasks.FrameCritical.WorkerCount", 1, "Frame-critical task workers. Sweep explicitly before changing the product default."};
ConsoleVariable<std::uint32_t> CVarTaskBackgroundWorkerCount{"r.Tasks.Background.WorkerCount", 1, "Background task workers. Sweep independently from frame-critical work."};
ConsoleVariable<std::uint32_t> CVarTaskBlockingIoWorkerCount{"r.Tasks.BlockingIo.WorkerCount", 1, "Blocking-I/O task workers. Keep bounded independently from CPU task lanes."};
ConsoleVariable<bool> CVarTaskSerialExecution{"r.Tasks.SerialExecution", false, "Run task kernels directly on their deterministic caller-thread path."};
