// Builds the world state of one level from its description and loaded scene.

#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Level/LevelSceneOverrides.h"
#include "SceneLoading/LoadedScene.h"

#include <algorithm>
#include <utility>

GameWorldState::GameWorldState(const LevelDesc& level, LoadedScene&& loaded, std::uint32_t sceneIdentity, std::stop_token stop) :
	m_meshResources(std::move(loaded.meshes)),
	m_materials{std::move(loaded.materials), sceneIdentity}
{
	const SceneDesc& scene = loaded.description;
	AddCameras(level, scene);
	for (const SceneLightDesc& light : level.lights)
	{
		AddLight(SceneLightDesc(light));
	}

	const std::size_t meshCount = scene.instances.size();
	m_scene->Meshes.Reserve(meshCount);
	m_meshBindings.reserve(meshCount);
	AddMeshes(level, scene, stop);
	m_meshChanged.resize(meshCount);
	m_materialSources = scene.materialAssetReferences;

	if (level.bImportSceneLights)
	{
		for (const SceneLightDesc& light : scene.lights)
		{
			AddLight(SceneLightDesc(light));
		}
	}

	m_animation.Prepare(m_scene->Meshes.GetComponents(), m_meshBindings, std::move(loaded.animations), std::move(loaded.skeletons), sceneIdentity);
	m_scene->Sky = level.sky;
}

EntityId GameWorldState::CreateEntity()
{
	if (m_nextEntitySlot == EntityId::InvalidSlot)
	{
		throw Diagnostics::Error("The level exceeds the entity capacity.");
	}
	return EntityId(m_nextEntitySlot++);
}

void GameWorldState::AddCamera(const CameraDesc& camera)
{
	EditScene().Cameras.Add({.Entity = CreateEntity(), .Description = camera});
}

// A world always has a camera to look through, even when neither the level nor its scene brings one.
void GameWorldState::AddCameras(const LevelDesc& level, const SceneDesc& scene)
{
	std::ranges::for_each(level.cameras, [this](const CameraDesc& camera) { AddCamera(camera); });
	if (level.bImportSceneCameras)
	{
		std::ranges::for_each(scene.cameras, [this](const CameraDesc& camera) { AddCamera(camera); });
	}
	if (m_scene->Cameras.GetComponents().empty())
	{
		AddCamera(CameraDesc{});
	}

	if (level.activeCamera >= m_scene->Cameras.GetComponents().size())
	{
		throw Diagnostics::Error("The camera the level opens with does not exist.");
	}
	EditScene().ActiveCamera = level.activeCamera;
}

void GameWorldState::AddLight(SceneLightDesc&& light)
{
	NormalizeLightTransform(light);
	EditScene().Lights.Add({CreateEntity(), std::move(light)});
}

// Static meshes come before skeletal ones. The level's overrides are sorted by scene record.
void GameWorldState::AddMeshes(const LevelDesc& level, const SceneDesc& scene, std::stop_token stop)
{
	if (!level.objects.empty() && level.objects.back().SourceRecord >= scene.instances.size())
	{
		throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
	}
	const auto fallbackMaterial = static_cast<std::uint32_t>(scene.materialAssetReferences.size());
	for (const SceneMeshKind kind : {SceneMeshKind::Static, SceneMeshKind::Skeletal})
	{
		std::span<const LevelObjectOverride> overrides = level.objects;
		const bool bSkeletal = kind == SceneMeshKind::Skeletal;
		for (std::uint32_t record = 0; record < scene.instances.size(); ++record)
		{
			if (stop.stop_requested())
			{
				throw Diagnostics::Error("Scene load cancelled during world construction.");
			}
			const SceneInstanceDesc& instance = scene.instances[record];
			const SceneMeshReference& resource = scene.meshAssetReferences[instance.meshAssetIndex];
			const bool bHasOverride = !overrides.empty() && overrides.front().SourceRecord == record;
			const LevelObjectOverride* saved = bHasOverride ? &overrides.front() : nullptr;
			overrides = overrides.subspan(bHasOverride ? 1 : 0);
			if (resource.meshAssetKind != kind)
			{
				continue;
			}

			WorldMeshReadData mesh{
				.Entity = CreateEntity(),
				.LocalTransform = saved ? saved->LocalTransform : Transform(DirectX::XMLoadFloat4x4(&instance.worldTransform)),
				.Material = saved ? ResolveSceneObjectMaterial(scene, *saved) : MaterialHandle(instance.materialAssetIndex),
				.MeshAssetId = resource.meshAssetId,
				.Kind = kind,
				.bVisible = saved ? saved->bVisible : true};
			const MeshInstance binding{
				.SourceInstanceId = instance.sourceInstanceId,
				.SourceNodeIndex = instance.sourceNodeIndex,
				.SourceRecord = record,
				.SkeletonAssetId = bSkeletal ? scene.skeletonRefs[instance.skeletonRefIndex] : Assets::InvalidAssetId,
				.MeshResourceIndex = instance.meshAssetIndex};
			AddMesh(std::move(mesh), binding, fallbackMaterial);
		}
	}
}

// A mesh without a material takes the slot after the scene's materials, which holds the default material.
void GameWorldState::AddMesh(WorldMeshReadData mesh, MeshInstance binding, std::uint32_t fallbackMaterial)
{
	const std::uint32_t material = mesh.Material.IsValid() ? mesh.Material.GetIndex() : fallbackMaterial;
	if (material == m_materials.Values.size())
	{
		m_materials.Values.emplace_back();
	}
	mesh.Material = MaterialHandle(material, m_materials.Generation);
	m_scene->Meshes.Add(std::move(mesh));
	m_meshBindings.push_back(binding);
}
