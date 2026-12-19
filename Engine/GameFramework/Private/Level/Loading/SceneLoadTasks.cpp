#include "PCH.h"

#include "Level/Loading/SceneLoadRun.h"

#include "Core/Public/Diagnostics/Error.h"

#include <TaskScheduler_c.h>
#include <new>

namespace Assets
{
	SceneLoadRun::~SceneLoadRun() noexcept
	{
		Cancel();
		// Waiting in submission order also settles a second task submitted by the first.
		for (auto& range : m_ranges)
		{
			if (range.Task)
			{
				if (!enkiIsPinnedTaskComplete(range.Scheduler, range.Task))
				{
					enkiWaitForPinnedTask(range.Scheduler, range.Task);
				}
				enkiDeletePinnedTask(range.Scheduler, range.Task);
			}
		}
	}

	void SceneLoadRun::PrepareRangeTasks()
	{
		if (!m_ranges.front().Scheduler && !m_ranges.back().Scheduler)
		{
			return;
		}
		if (!m_ranges.front().Scheduler || !m_ranges.back().Scheduler)
		{
			throw Diagnostics::Error("Scene loading requires both native execution lanes or neither.");
		}

		// Use both existing workers so the ranges can overlap even with one worker per lane.
		const auto rangeCount = m_sceneAsset.empty() ? 1u : m_ranges.size();
		for (std::size_t index = 0; index < rangeCount; ++index)
		{
			auto& range = m_ranges[index];
			const auto config = enkiGetTaskSchedulerConfig(range.Scheduler);
			if (!config.numTaskThreadsToCreate)
			{
				throw Diagnostics::Error("Scene loading requires physical native workers.");
			}
			range.Task = enkiCreatePinnedTask(
			    range.Scheduler,
			    [](void* argument) noexcept
			    {
				    auto& work = *static_cast<ResourceRange*>(argument);
				    work.Owner.Load(work);
			    },
			    config.numExternalTaskThreads + 1);

			if (!range.Task)
			{
				throw std::bad_alloc();
			}
			enkiSetArgsPinnedTask(range.Task, &range);
		}
	}

	void SceneLoadRun::Submit(ResourceRange& range) noexcept
	{
		if (range.Task)
		{
			enkiAddPinnedTask(range.Scheduler, range.Task);
		}
		else
		{
			Load(range);
		}
	}

	void SceneLoadRun::FinishRange(ResourceRange& range) noexcept
	{
		// The last range sees all outputs. Native settlement still guards task and input lifetime.
		const bool bLastRange = m_remainingRanges.fetch_sub(1, std::memory_order_acq_rel) == 1;
		const bool bCanPrepare = bLastRange && !IsCancelled();
		if (!bCanPrepare || FirstFailure())
		{
			return;
		}
		try
		{
			PrepareInstallation();
		}
		catch (...)
		{
			range.Failure = std::current_exception();
		}
	}

	bool SceneLoadRun::IsSettled() const noexcept
	{
		if (!m_bStarted)
		{
			return false;
		}
		// The first range admits the second before the first can settle.
		for (const auto& range : m_ranges)
		{
			if (range.Task && !enkiIsPinnedTaskComplete(range.Scheduler, range.Task))
			{
				return false;
			}
		}
		return true;
	}
}
