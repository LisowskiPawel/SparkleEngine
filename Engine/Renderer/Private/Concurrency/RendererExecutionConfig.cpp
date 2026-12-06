#include "PCH.h"

#include "Renderer/Public/Concurrency/RendererExecutionConfig.h"
#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/CVars/RHICVars.h"
#include <TaskScheduler_c.h>

void RendererExecutionConfig::Validate() const
{
	if (FrameScheduler || IoScheduler || BackgroundScheduler)
	{
		if (!FrameScheduler || !IoScheduler || !BackgroundScheduler)
		{
			throw Diagnostics::Error("Renderer requires all native frame/CPU/I/O resources, or none.");
		}
		const bool bFrameAliased = FrameScheduler == IoScheduler || FrameScheduler == BackgroundScheduler;
		if (bFrameAliased || IoScheduler == BackgroundScheduler)
		{
			throw Diagnostics::Error("Renderer frame, CPU and I/O resources must have independent physical workers.");
		}
		const auto frame = enkiGetTaskSchedulerConfig(FrameScheduler);
		const auto cpu = enkiGetTaskSchedulerConfig(BackgroundScheduler);
		const auto io = enkiGetTaskSchedulerConfig(IoScheduler);
		const bool bSomeWorkersMissing = frame.numTaskThreadsToCreate == 0 || cpu.numTaskThreadsToCreate == 0;
		const bool bAnyWorkersMissing = bSomeWorkersMissing || io.numTaskThreadsToCreate == 0;
		const std::uint64_t workers = static_cast<std::uint64_t>(frame.numTaskThreadsToCreate) + cpu.numTaskThreadsToCreate + io.numTaskThreadsToCreate;
		if (bAnyWorkersMissing || workers > 256)
		{
			throw Diagnostics::Error("Renderer native resources require positive capacities with at most 256 physical workers in total.");
		}
		const bool bSomeSlotsMissing = frame.numExternalTaskThreads == 0 || cpu.numExternalTaskThreads == 0;
		const bool bAnySlotsMissing = bSomeSlotsMissing || io.numExternalTaskThreads == 0;
		if (bAnySlotsMissing)
		{
			throw Diagnostics::Error("Renderer requires an external registration slot in each native resource.");
		}
	}
	if (CVarMaximumFramesInFlight.Get() < FrameQueueCapacity)
	{
		throw Diagnostics::Error("r.MaximumFramesInFlight must provide at least two GPU frame slots for the renderer's bounded CPU handoff.");
	}
}
