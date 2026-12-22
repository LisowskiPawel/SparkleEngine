#include "World/Loading/LevelInstallation.h"

#include "World/GameWorldState.h"

#include <chrono>
#include <utility>

LevelInstallation::LevelInstallation(Assets::SceneLoadPackage&& package, ECS::GameWorldState& state) :
	m_package(std::move(package))
{
	auto& resources = state.m_resources;
	resources.Meshes = std::move(m_package.meshResources);
	resources.LoadMaterials(std::move(m_package.materials), std::move(m_package.materialSources));
	state.m_variantMappings = std::move(m_package.materialVariantMappings);
}

bool LevelInstallation::Advance(ECS::GameWorldState& state, std::uint32_t sceneIdentity)
{
	using Clock = std::chrono::steady_clock;
	constexpr std::size_t MaximumEntities = 512;
	const auto deadline = Clock::now() + std::chrono::milliseconds(2);

	for (std::size_t installed = 0; installed < MaximumEntities && Clock::now() < deadline; ++installed)
	{
		if (m_nextCamera == 0)
		{
			state.AddCamera(std::move(m_package.cameras[m_nextCamera++]), true);
		}
		else if (m_nextLight < m_package.authoredLightCount)
		{
			state.AddLight(std::move(m_package.lights[m_nextLight++]));
		}
		else if (m_nextMesh < m_package.meshes.size())
		{
			state.AddMesh(std::move(m_package.meshes[m_nextMesh++]), sceneIdentity);
		}
		else if (m_nextCamera < m_package.cameras.size())
		{
			const auto index = m_nextCamera++;
			state.AddCamera(std::move(m_package.cameras[index]), index == m_package.activeCamera);
		}
		else if (m_nextLight < m_package.lights.size())
		{
			state.AddLight(std::move(m_package.lights[m_nextLight++]));
		}
		else
		{
			Finish(state, sceneIdentity);
			return true;
		}
	}
	return false;
}

void LevelInstallation::Finish(ECS::GameWorldState& state, std::uint32_t sceneIdentity)
{
	state.m_animationEvaluation.Prepare(
		state.m_scene->Meshes.GetComponents(),
		state.GetMeshBindings(),
		std::move(m_package.animations),
		std::move(m_package.skeletons),
		sceneIdentity);
	state.m_meshInstanceGroups = std::move(m_package.meshInstanceGroups);
	if (!m_package.materialVariantNames.empty())
	{
		state.EditScene().MaterialVariantNames = std::make_shared<const std::vector<std::string>>(std::move(m_package.materialVariantNames));
	}

	state.EditScene().Sky = std::move(m_package.sky);
}
