#include "PCH.h"
#include "World/Systems/GameWorldSystems.h"
#include "World/GameWorldState.h"
#include "World/ECS/EntityIterationScope.h"
#include "World/Resources/LevelResources.h"
#include "World/Systems/CameraMovementSystem.h"
#include <TaskScheduler_c.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <new>

namespace ECS
{
	template <class System> struct WorldSystemRange final
	{
		System& Work;
		bool (System::*Kernel)(std::uint32_t, std::uint32_t);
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
				if (!(range.Work.*range.Kernel)(begin, end))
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

	template <class System>
	static auto CreateSystemRange(enkiTaskScheduler* scheduler, WorldSystemRange<System>& range, std::uint32_t grain, std::uint32_t serialThreshold, std::uint32_t maximumPartitions = 16)
	{
		auto destroy = [scheduler](enkiTaskSet* task)
		{
			enkiDeleteTaskSet(scheduler, task);
		};
		auto task = std::unique_ptr<enkiTaskSet, decltype(destroy)>(enkiCreateTaskSet(scheduler, &WorldSystemRange<System>::Run), destroy);
		if (!task)
		{
			throw std::bad_alloc();
		}

		const auto count = (std::max) (range.Count, 1u);
		const auto boundedGrain = (std::max) (grain, 1u + (count - 1) / maximumPartitions);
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

	GameWorldSystemExecution::GameWorldSystemExecution(GameWorldState& state, const GameWorldSystemExecutionContext& context, std::span<const EntityId> dirtyTransforms) :
	    m_animation(state.m_animationEvaluation, context.Camera.DeltaSeconds),
	    m_transform(state.m_registry, dirtyTransforms),
	    m_extraction(state.m_registry, context.Resources, context.SceneIdentity, state.m_extraction.GetMeshSlots())
	{
	}

	bool GameWorldSystemExecution::Execute(enkiTaskScheduler* scheduler)
	{
		return scheduler ? RunParallelRanges(scheduler) : RunRangesOnCallingThread();
	}

	bool GameWorldSystemExecution::RunRangesOnCallingThread()
	{
		return m_animation.Run(0, m_animation.GetAnimationCount()) && m_transform.RunTransforms(0, m_transform.GetDirtyTransformCount()) && m_extraction.Run(0, m_extraction.GetMeshCount());
	}

	bool GameWorldSystemExecution::RunParallelRanges(enkiTaskScheduler* scheduler)
	{
		std::atomic<bool> bSucceeded{true};
		WorldSystemRange animation{m_animation, &AnimationSystemExecution::Run, m_animation.GetAnimationCount(), bSucceeded};
		WorldSystemRange transforms{m_transform, &TransformSystemExecution::RunTransforms, m_transform.GetDirtyTransformCount(), bSucceeded};
		WorldSystemRange meshes{m_extraction, &MeshExtractionSystemExecution::Run, m_extraction.GetMeshCount(), bSucceeded};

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

	bool GameWorldState::ExecuteSystems(const GameWorldSystemExecutionContext& context)
	{
		m_extraction.Prepare(GetMeshEntities().size());

		EntityIterationScope iteration(m_registry);
		if (!iteration.IsValid())
		{
			return false;
		}

		CameraMovementSystem camera(m_registry, m_activeCamera, context.Camera);
		const EntityId changedCamera = camera.Update();
		if (changedCamera.IsValid())
		{
			MarkTransformDirty(changedCamera);
			RecordChange(changedCamera);
		}

		// Workers borrow these IDs until the dependent mesh extraction has settled.
		const auto dirtyTransforms = PrepareDirtyTransforms();
		GameWorldSystemExecution systems(*this, context, dirtyTransforms);
		const bool bExecuted = systems.Execute(context.Scheduler);
		if (bExecuted)
		{
			CommitExtraction();
			m_dirtyTransforms.clear();
			m_bEvaluateAllTransforms = false;
		}
		return bExecuted;
	}
}
