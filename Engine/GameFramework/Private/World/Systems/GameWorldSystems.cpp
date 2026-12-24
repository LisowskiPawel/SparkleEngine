#include "World/GameWorldState.h"

#include <TaskScheduler.h>
#include <algorithm>
#include <atomic>

namespace ECS
{
	bool GameWorldState::ExecuteSystems(enki::TaskScheduler* scheduler, const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
	{
		const float elapsed = (std::max) (0.0f, deltaSeconds);
		UpdateCamera(intent, navigation, elapsed);
		return RunFrameRanges(scheduler, elapsed);
	}

	bool GameWorldState::RunFrameRanges(enki::TaskScheduler* scheduler, float elapsed)
	{
		const auto poseCount = m_animationEvaluation.GetPoseCount();
		const auto meshCount = static_cast<std::uint32_t>(m_meshFrame.size());
		if (!scheduler)
		{
			if (!m_animationEvaluation.Evaluate(0, poseCount, elapsed))
			{
				return false;
			}
			ExtractMeshRange(0, meshCount);
			return true;
		}

		std::atomic<bool> bSucceeded{true};
		enki::TaskSet animation(
		    poseCount,
		    [this, elapsed, &bSucceeded](enki::TaskSetPartition range, std::uint32_t) noexcept
		    {
			    if (!m_animationEvaluation.Evaluate(range.start, range.end, elapsed))
			    {
				    bSucceeded.store(false, std::memory_order_relaxed);
			    }
		    });
		enki::TaskSet meshes(meshCount, [this](enki::TaskSetPartition range, std::uint32_t) noexcept { ExtractMeshRange(range.start, range.end); });
		const auto minRange = [](std::uint32_t count, std::uint32_t grain, std::uint32_t serialThreshold)
		{
			const auto boundedGrain = (std::max) (grain, 1u + count / 16);
			return count <= serialThreshold ? count : boundedGrain;
		};

		// Submit both disjoint outputs before waiting, and keep their inputs alive until both settle.
		if (poseCount)
		{
			animation.m_MinRange = minRange(poseCount, 2, 4);
			scheduler->AddTaskSetToPipe(&animation);
		}
		if (meshCount)
		{
			meshes.m_MinRange = minRange(meshCount, 64, 128);
			scheduler->AddTaskSetToPipe(&meshes);
			scheduler->WaitforTask(&meshes);
		}
		if (poseCount)
		{
			scheduler->WaitforTask(&animation);
		}
		return bSucceeded.load(std::memory_order_relaxed);
	}
}
