#include "World/Loading/LevelInstallation.h"

#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

#include <algorithm>
#include <chrono>
#include <utility>

LevelInstallation::LevelInstallation(std::unique_ptr<Assets::SceneLoadPackage> package, LevelResources& resources) :
	m_package(std::move(package))
{
	auto& payload = *m_package;
	resources.Meshes = std::move(payload.meshResources);
	resources.Skeletons = std::move(payload.skeletons);
	resources.LoadMaterials(std::move(payload.materials), std::move(payload.materialSources));
}

bool LevelInstallation::Advance(ECS::GameWorldState& state, std::uint32_t sceneIdentity)
{
	using Clock = std::chrono::steady_clock;
	constexpr std::size_t MaximumEntities = 512;
	const auto deadline = Clock::now() + std::chrono::milliseconds(2);
	auto& payload = *m_package;

	for (std::size_t installed = 0; installed < MaximumEntities && Clock::now() < deadline; ++installed)
	{
		if (m_nextCamera == 0)
		{
			state.AddCamera(std::move(payload.cameras[m_nextCamera++]), true);
		}
		else if (m_nextLight < m_package->authoredLightCount)
		{
			state.AddLight(std::move(payload.lights[m_nextLight++]));
		}
		else if (m_nextMesh < payload.meshes.size())
		{
			InstallMesh(state, sceneIdentity);
		}
		else if (m_nextCamera < payload.cameras.size())
		{
			const auto index = m_nextCamera++;
			state.AddCamera(std::move(payload.cameras[index]), index == m_package->activeCamera);
		}
		else if (m_nextLight < payload.lights.size())
		{
			state.AddLight(std::move(payload.lights[m_nextLight++]));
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
	auto& payload = *m_package;
	auto& mesh = payload.meshes[m_nextMesh++];
	auto& resources = state.m_resources;
	mesh.View.Material = resources.BindMaterial(mesh.View.Material, sceneIdentity);
	const EntityId entity = state.AddMesh(mesh);

	const auto mappings = std::ranges::equal_range(payload.materialVariantMappings, mesh.Binding.MeshResourceIndex, {}, &Assets::CookedSceneMaterialVariantMappingRecord::meshAssetIndex);
	for (const auto& mapping : mappings)
	{
		const auto material = resources.BindMaterial(MaterialHandle(mapping.materialAssetIndex), sceneIdentity);
		state.m_variantBindings.push_back({.Variant = mapping.variantIndex, .Entity = entity, .Material = material, .BaseMaterial = mesh.View.Material});
	}
}

void LevelInstallation::Finish(ECS::GameWorldState& state, std::uint32_t sceneIdentity)
{
	auto& payload = *m_package;
	auto& resources = state.m_resources;
	state.m_animationEvaluation.Prepare(state.m_meshes.GetComponents(), state.GetMeshBindings(), std::move(payload.animations), resources, sceneIdentity);
	state.m_meshInstanceGroups = std::move(payload.meshInstanceGroups);
	if (!payload.materialVariantNames.empty())
	{
		state.m_materialVariantNames = std::make_shared<const std::vector<std::string>>(std::move(payload.materialVariantNames));
	}

	state.WriteSkyEnvironment(std::move(payload.sky));
}
