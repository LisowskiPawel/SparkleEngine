#include "Game/GameApplication.h"

#include "Core/Public/Console/CVar.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <TaskScheduler.h>
#include <algorithm>

namespace TaskRuntimeCVars
{
	static ConsoleVariable<std::uint32_t> g_frameCriticalWorkerCount{"task.FrameCriticalWorkerCount", 1, "Frame-critical task workers. Sweep explicitly before changing the product default."};
	static ConsoleVariable<std::uint32_t> g_backgroundWorkerCount{"task.BackgroundWorkerCount", 1, "Background task workers. Sweep independently from frame-critical work."};
	static ConsoleVariable<std::uint32_t> g_blockingIoWorkerCount{"task.BlockingIoWorkerCount", 1, "Blocking-I/O task workers. Keep bounded independently from CPU task lanes."};
	static ConsoleVariable<bool> g_bSerialExecution{"task.SerialExecution", false, "Run task kernels directly on their deterministic caller-thread path."};
}

// enkiTS cannot unwind a partial start while its launched workers still use the scheduler.
static std::unique_ptr<enki::TaskScheduler> CreateExecutionScheduler(std::uint32_t workers, void (*threadStart)(std::uint32_t)) noexcept
{
	auto scheduler = std::make_unique<enki::TaskScheduler>();
	enki::TaskSchedulerConfig config{.numTaskThreadsToCreate = workers, .numExternalTaskThreads = 1};
	config.profilerCallbacks.threadStart = threadStart;
	scheduler->Initialize(config);
	return scheduler;
}

void GameApplication::InitializeExecution()
{
	const auto frameWorkers = TaskRuntimeCVars::g_frameCriticalWorkerCount.Get();
	const auto backgroundWorkers = TaskRuntimeCVars::g_backgroundWorkerCount.Get();
	const auto ioWorkers = TaskRuntimeCVars::g_blockingIoWorkerCount.Get();
	const std::uint64_t totalWorkers = static_cast<std::uint64_t>(frameWorkers) + backgroundWorkers + ioWorkers;
	if (totalWorkers == 0 || TaskRuntimeCVars::g_bSerialExecution.Get())
	{
		return;
	}
	const auto smallestCapacity = std::min({frameWorkers, backgroundWorkers, ioWorkers});
	if (totalWorkers > 256 || smallestCapacity == 0)
	{
		throw Diagnostics::Error("Native task capacities require all zero or positive frame/background/I/O counts, with at most 256 workers in total.");
	}
	m_frameScheduler = CreateExecutionScheduler(frameWorkers, [](std::uint32_t) { Threading::SetCurrentThreadRole(L"Sparkle.Task.FrameCritical"); });
	m_backgroundScheduler = CreateExecutionScheduler(backgroundWorkers, [](std::uint32_t) { Threading::SetCurrentThreadRole(L"Sparkle.Task.Background"); });
	m_ioScheduler = CreateExecutionScheduler(ioWorkers, [](std::uint32_t) { Threading::SetCurrentThreadRole(L"Sparkle.Task.BlockingIo"); });
}
