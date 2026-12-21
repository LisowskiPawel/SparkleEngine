#include "World/Loading/LevelInstallation.h"

#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

#include <algorithm>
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
			InstallMesh(state, sceneIdentity);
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

void LevelInstallation::InstallMesh(ECS::GameWorldState& state, std::uint32_t sceneIdentity)
{
	auto& mesh = m_package.meshes[m_nextMesh++];
	auto& resources = state.m_resources;
	mesh.View.Material = resources.BindMaterial(mesh.View.Material, sceneIdentity);
	const EntityId entity = state.AddMesh(mesh);

	const auto mappings = std::ranges::equal_range(m_package.materialVariantMappings, mesh.Binding.MeshResourceIndex, {}, &Assets::CookedSceneMaterialVariantMappingRecord::meshAssetIndex);
	for (const auto& mapping : mappings)
	{
		const auto material = resources.BindMaterial(MaterialHandle(mapping.materialAssetIndex), sceneIdentity);
		state.m_variantBindings.push_back({.Variant = mapping.variantIndex, .Entity = entity, .Material = material, .BaseMaterial = mesh.View.Material});
	}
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
	if (!m_package.materialVariantNames.empty())
	{
		state.m_materialVariantNames = std::make_shared<const std::vector<std::string>>(std::move(m_package.materialVariantNames));
	}

	state.m_skyEnvironment = std::move(m_package.sky);
}
