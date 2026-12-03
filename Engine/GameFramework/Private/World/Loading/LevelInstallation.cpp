#include "PCH.h"
#include "World/Loading/LevelInstallation.h"

#include "Core/Public/Diagnostics/Error.h"
#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"

#include <algorithm>
#include <chrono>
#include <utility>

LevelInstallation::LevelInstallation(std::unique_ptr<Assets::SceneLoadPackage> package, LevelResources& resources) :
    m_package(std::move(package))
{
	auto& payload = m_package->Payload;
	resources.Meshes = std::move(payload.meshResources);
	resources.Skeletons.Append(std::move(payload.skeletons));
	resources.LoadMaterials(std::move(payload.materials), std::move(payload.materialSources), std::move(payload.texturePaths));
}

bool LevelInstallation::Advance(ECS::GameWorldState& state, LevelResources& resources, std::uint32_t sceneIdentity)
{
	using Clock = std::chrono::steady_clock;
	constexpr std::size_t MaximumEntities = 512;
	const auto deadline = Clock::now() + std::chrono::milliseconds(2);
	auto& payload = m_package->Payload;

	for (std::size_t installed = 0; installed < MaximumEntities && Clock::now() < deadline; ++installed)
	{
		EntityId entity;
		if (m_nextCamera == 0)
		{
			entity = state.AddCamera(std::move(payload.cameras[m_nextCamera++]), true);
		}
		else if (m_nextLight < m_package->AuthoredLightCount)
		{
			entity = state.AddLight(std::move(payload.lights[m_nextLight++]));
		}
		else if (m_nextAnimation < payload.animations.size())
		{
			entity = state.AddAnimationClip(std::move(payload.animations[m_nextAnimation++]), resources.AnimationClips);
		}
		else if (m_nextMesh < payload.meshes.size())
		{
			InstallMesh(state, resources, sceneIdentity);
			continue;
		}
		else if (m_nextCamera < payload.cameras.size())
		{
			const auto index = m_nextCamera++;
			entity = state.AddCamera(std::move(payload.cameras[index]), index == m_package->ActiveCamera);
		}
		else if (m_nextLight < payload.lights.size())
		{
			entity = state.AddLight(std::move(payload.lights[m_nextLight++]));
		}
		else
		{
			Finish(state, resources, sceneIdentity);
			return true;
		}

		if (!entity.IsValid())
		{
			throw Diagnostics::Error("The world could not install a level entity.");
		}
	}
	return false;
}

void LevelInstallation::InstallMesh(ECS::GameWorldState& state, LevelResources& resources, std::uint32_t sceneIdentity)
{
	auto& payload = m_package->Payload;
	auto& mesh = payload.meshes[m_nextMesh++];
	mesh.Material = resources.BindMaterial(mesh.Material, sceneIdentity);
	const EntityId entity = state.AddMesh(mesh);
	if (!entity.IsValid())
	{
		throw Diagnostics::Error("The world could not install a mesh instance.");
	}

	const auto mappings = std::ranges::equal_range(payload.materialVariantMappings, mesh.MeshResourceIndex, {}, &Assets::CookedSceneMaterialVariantMappingRecord::meshAssetIndex);
	for (const auto& mapping : mappings)
	{
		const auto material = resources.BindMaterial(MaterialHandle(mapping.materialAssetIndex), sceneIdentity);
		m_variantBindings.push_back({.Variant = mapping.variantIndex, .Entity = entity, .Material = material, .BaseMaterial = mesh.Material});
	}
}

void LevelInstallation::Finish(ECS::GameWorldState& state, LevelResources& resources, std::uint32_t sceneIdentity)
{
	auto& payload = m_package->Payload;
	for (SceneMeshInstanceGroupData& group : payload.meshInstanceGroups)
	{
		if (group.materialHandle.IsValid())
		{
			group.materialHandle = resources.BindMaterial(group.materialHandle, sceneIdentity);
		}
	}
	state.SetMeshInstanceGroups(std::move(payload.meshInstanceGroups));
	resources.MaterialVariants.Set(std::move(payload.materialVariantNames), std::move(m_variantBindings));

	if (m_package->Sky)
	{
		state.WriteSkyEnvironment(std::move(*m_package->Sky));
	}
}
