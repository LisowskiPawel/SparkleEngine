#include "World/Loading/LevelInstallation.h"

#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

#include <chrono>
#include <utility>

LevelInstallation::LevelInstallation(Assets::SceneLoadPackage&& package, LevelResources& resources) :
	m_package(std::move(package))
{
	resources.Meshes = std::move(m_package.meshResources);
	resources.LoadMaterials(std::move(m_package.materials), std::move(m_package.materialSources));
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
			auto& mesh = m_package.meshes[m_nextMesh++];
			mesh.View.Material = state.m_resources.BindMaterial(mesh.View.Material, sceneIdentity);
			if (!m_package.materialVariantMappings.empty())
			{
				state.m_variantBaseMaterials.push_back(mesh.View.Material);
			}
			state.AddMesh(std::move(mesh));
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
		state.m_meshes.GetComponents(),
		state.GetMeshBindings(),
		std::move(m_package.animations),
		std::move(m_package.skeletons),
		sceneIdentity);
	state.m_meshInstanceGroups = std::move(m_package.meshInstanceGroups);
	state.m_variantMappings = std::move(m_package.materialVariantMappings);
	if (!m_package.materialVariantNames.empty())
	{
		state.m_materialVariantNames = std::make_shared<const std::vector<std::string>>(std::move(m_package.materialVariantNames));
	}

	state.m_skyEnvironment = std::move(m_package.sky);
}
