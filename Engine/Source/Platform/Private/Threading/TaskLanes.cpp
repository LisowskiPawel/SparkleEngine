// The engine's worker threads, divided into lanes so frame-critical, background and blocking I/O work cannot starve one another.

#include "Platform/Public/Threading/TaskLanes.h"

#include "Core/Public/Console/ConsoleVariable.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <algorithm>
#include <cstdint>

static ConsoleVariable<std::uint32_t> CVarTaskFrameCriticalWorkerCount{"task.FrameCriticalWorkerCount", 1, "Frame-critical task workers. Sweep explicitly before changing the product default."};
static ConsoleVariable<std::uint32_t> CVarTaskBackgroundWorkerCount{"task.BackgroundWorkerCount", 1, "Background task workers. Sweep independently from frame-critical work."};
static ConsoleVariable<std::uint32_t> CVarTaskBlockingIoWorkerCount{"task.BlockingIoWorkerCount", 1, "Blocking-I/O task workers. Keep bounded independently from CPU task lanes."};
static ConsoleVariable<bool> CVarTaskSerialExecution{"task.SerialExecution", false, "Run task kernels directly on their deterministic caller-thread path."};

static constexpr std::uint64_t MaximumWorkerCount = 256;

using WorkerThreadStart = void (*)(std::uint32_t);

// enkiTS cannot unwind a partial start while its launched workers still use the scheduler.
static std::unique_ptr<enki::TaskScheduler> StartScheduler(std::uint32_t workerCount, WorkerThreadStart nameWorkerThread) noexcept
{
	// The one external slot belongs to the thread that waits on this lane without owning it.
	enki::TaskSchedulerConfig config{.numTaskThreadsToCreate = workerCount, .numExternalTaskThreads = 1};
	config.profilerCallbacks.threadStart = nameWorkerThread;

	std::unique_ptr<enki::TaskScheduler> scheduler = std::make_unique<enki::TaskScheduler>();
	scheduler->Initialize(config);
	return scheduler;
}

TaskLanes::TaskLanes()
{
	const std::uint32_t frameCriticalWorkers = CVarTaskFrameCriticalWorkerCount.Get();
	const std::uint32_t backgroundWorkers = CVarTaskBackgroundWorkerCount.Get();
	const std::uint32_t blockingIoWorkers = CVarTaskBlockingIoWorkerCount.Get();
	const std::uint64_t totalWorkers = static_cast<std::uint64_t>(frameCriticalWorkers) + backgroundWorkers + blockingIoWorkers;

	const bool bSerial = totalWorkers == 0 || CVarTaskSerialExecution.Get();
	if (bSerial)
	{
		return;
	}

	const std::uint32_t smallestLane = std::min({frameCriticalWorkers, backgroundWorkers, blockingIoWorkers});
	if (smallestLane == 0 || totalWorkers > MaximumWorkerCount)
	{
		throw Diagnostics::Error("Task lanes require all zero or all positive frame/background/I/O worker counts, with at most 256 workers in total.");
	}

	m_frameCritical = StartScheduler(frameCriticalWorkers, [](std::uint32_t) { Threading::SetCurrentThreadRole(L"Sparkle.Task.FrameCritical"); });
	m_background = StartScheduler(backgroundWorkers, [](std::uint32_t) { Threading::SetCurrentThreadRole(L"Sparkle.Task.Background"); });
	m_blockingIo = StartScheduler(blockingIoWorkers, [](std::uint32_t) { Threading::SetCurrentThreadRole(L"Sparkle.Task.BlockingIo"); });
}

TaskLanes::~TaskLanes() = default;

ExternalLaneThread::ExternalLaneThread(enki::TaskScheduler* lane) :
	m_lane(lane)
{
	if (m_lane && !m_lane->RegisterExternalTaskThread())
	{
		throw Diagnostics::Error("The task lane's external slot is already taken by another thread.");
	}
}

ExternalLaneThread::~ExternalLaneThread() noexcept
{
	if (m_lane)
	{
		m_lane->DeRegisterExternalTaskThread();
	}
}
