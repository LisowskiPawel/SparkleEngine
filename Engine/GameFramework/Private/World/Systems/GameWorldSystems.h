#pragma once

#include "World/Systems/CameraSimulationInput.h"
#include "World/Systems/Execution/AnimationSystemExecution.h"
#include "World/Systems/Execution/MeshExtractionSystemExecution.h"
#include "World/Systems/Execution/TransformSystemExecution.h"

#include <cstdint>
#include <span>

struct LevelResources;
struct enkiTaskScheduler;

namespace ECS
{
	class GameWorldState;

	struct GameWorldSystemExecutionContext final
	{
		LevelResources& Resources;
		enkiTaskScheduler* Scheduler;
		std::uint32_t SceneIdentity;
		CameraSimulationInput Camera;
	};

	class GameWorldSystemExecution final
	{
	public:
		GameWorldSystemExecution(GameWorldState& state, const GameWorldSystemExecutionContext& context, std::span<const EntityId> dirtyTransforms);
		bool Execute(enkiTaskScheduler* scheduler);

	private:
		bool RunRangesOnCallingThread();
		bool RunParallelRanges(enkiTaskScheduler* scheduler);

		// Component storage stays fixed until every submitted task settles.
		AnimationSystemExecution m_animation;
		TransformSystemExecution m_transform;
		MeshExtractionSystemExecution m_extraction;
	};

}
