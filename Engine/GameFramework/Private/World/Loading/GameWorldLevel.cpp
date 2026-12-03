#include "PCH.h"
#include "World/GameWorld.h"

#include "Core/Public/Diagnostics/Error.h"
#include "World/Editing/WorldEditCommandQueue.h"
#include "World/GameWorldState.h"
#include "World/Loading/LevelInstallation.h"
#include "World/Resources/LevelResources.h"

#include <limits>
#include <utility>

void GameWorld::RetireLevel() noexcept
{
	if (HasPublishedLevel())
	{
		++m_generation;
	}
	m_editCommands->Clear();
	m_state.reset();
	m_resources.reset();
}

void GameWorld::BeginLevelInstallation(std::unique_ptr<Assets::SceneLoadPackage> package)
{
	if (m_generation >= (std::numeric_limits<std::uint32_t>::max)())
	{
		throw Diagnostics::Error("Level identity exceeds the render handle range.");
	}
	auto resources = std::make_unique<LevelResources>();
	auto state = std::make_unique<ECS::GameWorldState>();
	state->m_installation = std::make_unique<LevelInstallation>(std::move(package), *resources);
	m_state = std::move(state);
	m_resources = std::move(resources);
}

bool GameWorld::AdvanceLevelInstallation()
{
	const auto sceneIdentity = static_cast<std::uint32_t>(m_generation + 1);
	if (!m_state->m_installation->Advance(*m_state, *m_resources, sceneIdentity))
	{
		return false;
	}

	const CameraInputIntent noCameraInput;
	const ECS::GameWorldSystemExecutionContext initialFrame{
	    .Resources = *m_resources,
	    .Scheduler = m_frameScheduler,
	    .SceneIdentity = sceneIdentity,
	    .Camera = {.Intent = noCameraInput, .NavigationSettings = m_cameraNavigationSettings, .DeltaSeconds = 0.0f}};
	m_resources->AnimationClips.ResolveTargets(m_resources->Skeletons);
	m_state->m_animationEvaluation.Prepare(m_state->m_registry, m_resources->AnimationClips, m_resources->Skeletons);
	if (!m_state->ExecuteSystems(initialFrame))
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
