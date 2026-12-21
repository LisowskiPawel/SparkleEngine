#include "PCH.h"

#include "Level/Loading/SceneLoadRun.h"

#include "Core/Public/Diagnostics/Error.h"

namespace Assets
{
	SceneLoadRun::~SceneLoadRun() noexcept
	{
		Cancel();
		// Waiting in submission order also settles a second task submitted by the first.
		for (auto& range : m_ranges)
		{
			if (!range.GetIsComplete())
			{
				range.Scheduler->WaitforTask(&range);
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
		const auto rangeCount = m_level.sceneAsset.empty() ? 1u : m_ranges.size();
		for (std::size_t index = 0; index < rangeCount; ++index)
		{
			auto& range = m_ranges[index];
			const auto config = range.Scheduler->GetConfig();
			if (!config.numTaskThreadsToCreate)
			{
				throw Diagnostics::Error("Scene loading requires physical native workers.");
			}
			range.threadNum = config.numExternalTaskThreads + 1;
		}
	}

	void SceneLoadRun::ResourceRange::Submit() noexcept
	{
		if (Scheduler)
		{
			Scheduler->AddPinnedTask(this);
		}
		else
		{
			Execute();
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
		// The first range admits the second before the first can settle.
		return m_remainingRanges.load(std::memory_order_acquire) == 0 && m_ranges.front().GetIsComplete() && m_ranges.back().GetIsComplete();
	}
}
