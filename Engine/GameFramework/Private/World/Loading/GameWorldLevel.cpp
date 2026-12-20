#include "World/GameWorld.h"

#include "Core/Public/Diagnostics/Error.h"
#include "World/GameWorldState.h"
#include "World/Loading/LevelInstallation.h"

#include <limits>
#include <utility>

void GameWorld::RetireLevel() noexcept
{
	if (HasPublishedLevel())
	{
		++m_generation;
	}
	m_state.reset();
}

void GameWorld::BeginLevelInstallation(std::unique_ptr<Assets::SceneLoadPackage> package)
{
	if (m_generation >= (std::numeric_limits<std::uint32_t>::max)())
	{
		throw Diagnostics::Error("Level identity exceeds the render handle range.");
	}
	auto state = std::make_unique<ECS::GameWorldState>();
	state->m_installation = std::make_unique<LevelInstallation>(std::move(package), state->m_resources);
	m_state = std::move(state);
}

bool GameWorld::AdvanceLevelInstallation()
{
	const auto sceneIdentity = static_cast<std::uint32_t>(m_generation + 1);
	if (!m_state->m_installation->Advance(*m_state, sceneIdentity))
	{
		return false;
	}

	if (!m_state->ExecuteSystems(m_frameScheduler, sceneIdentity, {}, m_cameraNavigationSettings, 0.0f))
	{
		throw Diagnostics::Error("The world could not prepare the level for simulation.");
	}
	m_state->m_installation.reset();
	++m_generation;
	return true;
}

bool GameWorld::IsInstallingLevel() const noexcept
{
	return m_state && m_state->m_installation;
}

bool GameWorld::HasPublishedLevel() const noexcept
{
	return m_state && !m_state->m_installation;
}
