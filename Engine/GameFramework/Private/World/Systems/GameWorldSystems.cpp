#include "World/GameWorldState.h"

#include <TaskScheduler_c.h>
#include <algorithm>
#include <new>

namespace ECS
{
	struct FrameRanges final
	{
		GameWorldState& World;
		float Elapsed;
		std::uint32_t SceneIdentity;
		std::atomic<bool> bSucceeded{true};
	};

	bool GameWorldState::ExecuteSystems(enkiTaskScheduler* scheduler, std::uint32_t sceneIdentity, const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
	{
		const float elapsed = (std::max)(0.0f, deltaSeconds);
		UpdateCamera(intent, navigation, elapsed);
		if (!RunFrameRanges(scheduler, sceneIdentity, elapsed))
		{
			return false;
		}
		PublishReadView();
		return true;
	}

	bool GameWorldState::RunFrameRanges(enkiTaskScheduler* scheduler, std::uint32_t sceneIdentity, float elapsed)
	{
		const auto poseCount = m_animationEvaluation.GetPoseCount();
		const auto meshCount = static_cast<std::uint32_t>(m_meshFrame.size());
		if (!scheduler)
		{
			if (!m_animationEvaluation.Evaluate(0, poseCount, elapsed))
			{
				return false;
			}
			ExtractMeshRange(0, meshCount, sceneIdentity);
			return true;
		}

		FrameRanges ranges{*this, elapsed, sceneIdentity};

		const auto destroy = [scheduler](enkiTaskSet* task)
		{
			enkiDeleteTaskSet(scheduler, task);
		};
		using TaskSet = std::unique_ptr<enkiTaskSet, decltype(destroy)>;

		const auto animate = [](std::uint32_t begin, std::uint32_t end, std::uint32_t, void* arg) noexcept
		{
			auto& work = *static_cast<FrameRanges*>(arg);
			try
			{
				if (!work.World.m_animationEvaluation.Evaluate(begin, end, work.Elapsed))
				{
					work.bSucceeded = false;
				}
			}
			catch (...)
			{
				work.bSucceeded = false;
			}
		};
		const auto extract = [](std::uint32_t begin, std::uint32_t end, std::uint32_t, void* arg) noexcept
		{
			auto& work = *static_cast<FrameRanges*>(arg);
			work.World.ExtractMeshRange(begin, end, work.SceneIdentity);
		};

		TaskSet animation(enkiCreateTaskSet(scheduler, animate), destroy);
		TaskSet meshes(enkiCreateTaskSet(scheduler, extract), destroy);
		if (!animation || !meshes)
		{
			throw std::bad_alloc();
		}

		const auto minRange = [](std::uint32_t count, std::uint32_t grain, std::uint32_t serialThreshold)
		{
			const auto boundedGrain = (std::max)(grain, 1u + count / 16);
			return count <= serialThreshold ? count : boundedGrain;
		};
		// Submit both disjoint outputs before waiting, and keep their inputs alive until both settle.
		if (poseCount)
		{
			enkiAddTaskSetMinRange(scheduler, animation.get(), &ranges, poseCount, minRange(poseCount, 2, 4));
		}
		if (meshCount)
		{
			enkiAddTaskSetMinRange(scheduler, meshes.get(), &ranges, meshCount, minRange(meshCount, 64, 128));
			enkiWaitForTaskSet(scheduler, meshes.get());
		}
		if (poseCount)
		{
			enkiWaitForTaskSet(scheduler, animation.get());
		}
		return ranges.bSucceeded;
	}
}
