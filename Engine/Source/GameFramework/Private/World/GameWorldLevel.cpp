#include "GameFramework/Public/World/GameWorld.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "World/GameWorldState.h"

#include <limits>
#include <utility>

void GameWorld::RetireLevel() noexcept
{
	if (m_state)
	{
		++m_generation;
		m_state.reset();
	}
}

std::uint32_t GameWorld::GetNextLevelIdentity() const
{
	if (m_generation >= (std::numeric_limits<std::uint32_t>::max)())
	{
		throw Diagnostics::Error("Level identity exceeds the render handle range.");
	}
	return static_cast<std::uint32_t>(m_generation + 1);
}

void GameWorld::InstallLevel(std::unique_ptr<ECS::GameWorldState> state)
{
	const auto identity = GetNextLevelIdentity();
	enki::TaskScheduler* frameScheduler = m_tasks.GetFrameCritical();
	if (!state->ExecuteSystems(frameScheduler, {}, m_cameraNavigationSettings, 0.0f))
	{
		throw Diagnostics::Error("The world could not prepare the level for simulation.");
	}
	m_state = std::move(state);
	m_generation = identity;
}
