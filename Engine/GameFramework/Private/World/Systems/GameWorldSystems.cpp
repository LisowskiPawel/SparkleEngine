#include "World/GameWorldState.h"
#include "World/Systems/CameraMovementSystem.h"
#include <TaskScheduler_c.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <new>

namespace ECS
{
	template <class Kernel> struct WorldSystemRange final
	{
		Kernel Work;
		std::uint32_t Count;
		std::atomic<bool>& bSucceeded;
		std::uint32_t Grain = 1;

		static void Run(std::uint32_t begin, std::uint32_t end, std::uint32_t, void* argument) noexcept
		{
			auto& range = *static_cast<WorldSystemRange*>(argument);
			begin = static_cast<std::uint32_t>((std::min) (std::uint64_t{begin} * range.Grain, std::uint64_t{range.Count}));
			end = static_cast<std::uint32_t>((std::min) (std::uint64_t{end} * range.Grain, std::uint64_t{range.Count}));
			if (begin >= end || !range.bSucceeded.load())
			{
				return;
			}

			try
			{
				if (!range.Work(begin, end))
				{
					range.bSucceeded = false;
				}
			}
			catch (...)
			{
				range.bSucceeded = false;
			}
		}
	};

	template <class Kernel> static auto CreateSystemRange(enkiTaskScheduler* scheduler, WorldSystemRange<Kernel>& range, std::uint32_t grain, std::uint32_t serialThreshold)
	{
		auto destroy = [scheduler](enkiTaskSet* task)
		{
			enkiDeleteTaskSet(scheduler, task);
		};
		auto task = std::unique_ptr<enkiTaskSet, decltype(destroy)>(enkiCreateTaskSet(scheduler, &WorldSystemRange<Kernel>::Run), destroy);
		if (!task)
		{
			throw std::bad_alloc();
		}

		const auto count = (std::max) (range.Count, 1u);
		constexpr std::uint32_t MaximumPartitions = 16;
		const auto boundedGrain = (std::max) (grain, 1u + (count - 1) / MaximumPartitions);
		const auto minRange = count <= serialThreshold ? count : boundedGrain;
		range.Grain = minRange;
		const auto partitions = 1u + (count - 1) / minRange;
		enkiSetParamsTaskSet(task.get(), {&range, partitions, 1, 0});

		return task;
	}

	static auto DependOnSystem(enkiTaskScheduler* scheduler, enkiTaskSet* prerequisite, enkiTaskSet* dependent)
	{
		auto destroy = [scheduler](enkiDependency* dependency)
		{
			enkiDeleteDependency(scheduler, dependency);
		};
		auto dependency = std::unique_ptr<enkiDependency, decltype(destroy)>(enkiCreateDependency(scheduler), destroy);
		if (!dependency)
		{
			throw std::bad_alloc();
		}

		enkiSetDependency(dependency.get(), enkiGetCompletableFromTaskSet(prerequisite), enkiGetCompletableFromTaskSet(dependent));
		return dependency;
	}

	bool GameWorldState::RunFrameRanges(enkiTaskScheduler* scheduler, std::uint32_t sceneIdentity, float deltaSeconds, std::span<const EntityId> dirtyTransforms)
	{
		const float elapsed = (std::max) (0.0f, deltaSeconds);
		const auto poseCount = static_cast<std::uint32_t>(m_animationEvaluation.GetPoseWork().size());
		const auto meshCount = static_cast<std::uint32_t>(m_meshFrame.size());
		if (!scheduler)
		{
			if (!m_animationEvaluation.Evaluate(0, poseCount, elapsed))
			{
				return false;
			}
			EvaluateTransforms(dirtyTransforms);
			ExtractMeshRange(0, meshCount, sceneIdentity);
			return true;
		}

		const auto evaluateAnimation = [this, elapsed](std::uint32_t begin, std::uint32_t end)
		{
			return m_animationEvaluation.Evaluate(begin, end, elapsed);
		};
		const auto evaluateTransforms = [this, dirtyTransforms](std::uint32_t begin, std::uint32_t end)
		{
			EvaluateTransforms(dirtyTransforms.subspan(begin, end - begin));
			return true;
		};
		const auto extractMeshes = [this, sceneIdentity](std::uint32_t begin, std::uint32_t end)
		{
			ExtractMeshRange(begin, end, sceneIdentity);
			return true;
		};

		std::atomic<bool> bSucceeded{true};
		WorldSystemRange animation{evaluateAnimation, poseCount, bSucceeded};
		WorldSystemRange transforms{evaluateTransforms, static_cast<std::uint32_t>(dirtyTransforms.size()), bSucceeded};
		WorldSystemRange meshes{extractMeshes, meshCount, bSucceeded};

		auto animationTask = CreateSystemRange(scheduler, animation, 2, 4);
		auto transformTask = CreateSystemRange(scheduler, transforms, 64, 128);
		auto meshTask = CreateSystemRange(scheduler, meshes, 64, 128);
		auto meshDependency = DependOnSystem(scheduler, transformTask.get(), meshTask.get());

		enkiAddTaskSet(scheduler, animationTask.get());
		enkiAddTaskSet(scheduler, transformTask.get());
		enkiWaitForTaskSet(scheduler, animationTask.get());
		enkiWaitForTaskSet(scheduler, meshTask.get());
		return bSucceeded.load();
	}

	bool GameWorldState::ExecuteSystems(enkiTaskScheduler* scheduler, std::uint32_t sceneIdentity, const CameraSimulationInput& input)
	{
		m_meshFrame.resize(GetMeshEntities().size());

		CameraMovementSystem camera(m_registry, m_activeCamera, input);
		const EntityId changedCamera = camera.Update();
		if (changedCamera.IsValid())
		{
			RecordChange(changedCamera);
		}

		// Workers borrow these IDs until the dependent mesh extraction has settled.
		const auto dirtyTransforms = PrepareDirtyTransforms();
		const bool bExecuted = RunFrameRanges(scheduler, sceneIdentity, input.DeltaSeconds, dirtyTransforms);
		if (bExecuted)
		{
			PublishPendingChanges();
			m_dirtyTransforms.clear();
			m_bEvaluateAllTransforms = false;
		}
		return bExecuted;
	}
}
