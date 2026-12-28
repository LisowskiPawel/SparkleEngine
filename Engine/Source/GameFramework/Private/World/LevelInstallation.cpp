// Builds the world state of one level from its description and loaded scene.

#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Level/LevelSceneOverrides.h"
#include "SceneLoading/LoadedScene.h"

#include <algorithm>
#include <utility>

GameWorldState::GameWorldState(const LevelDesc& level, LoadedScene&& loaded, std::uint32_t sceneIdentity, std::stop_token stop) :
	m_meshResources(std::move(loaded.Meshes)),
	m_materials{std::move(loaded.Materials), sceneIdentity}
{
	const SceneDesc& scene = loaded.Description;
	AddCameras(level, scene);

	for (const SceneLightDesc& light : level.Lights)
	{
		AddLight(light);
	}

	const std::size_t meshCount = scene.Instances.size();
	m_scene->Meshes.Reserve(meshCount);
	m_meshBindings.reserve(meshCount);
	AddMeshes(level, scene, stop);
	m_meshChanged.resize(meshCount);
	m_materialSources = scene.MaterialAssetReferences;

	if (level.bImportSceneLights)
	{
		for (const SceneLightDesc& light : scene.Lights)
		{
			AddLight(light);
		}
	}

	const auto& components = m_scene->Meshes.GetComponents();
	m_animation.Prepare(components, m_meshBindings, std::move(loaded.Animations), std::move(loaded.Skeletons), sceneIdentity);
	m_scene->Sky = level.Sky;
}

EntityId GameWorldState::CreateEntity()
{
	const bool bHasNextEntitySlot = m_nextEntitySlot == EntityId::InvalidSlot;
	if (bHasNextEntitySlot)
	{
		throw Diagnostics::Error("The level exceeds the entity capacity.");
	}

	auto resolvedEntity = EntityId(m_nextEntitySlot++);
	return resolvedEntity;
}

void GameWorldState::AddCamera(const CameraDesc& camera)
{
	EditScene().Cameras.Add({.Entity = CreateEntity(), .Description = camera});
}

// A world always has a camera to look through, even when neither the level nor its scene brings one.
void GameWorldState::AddCameras(const LevelDesc& level, const SceneDesc& scene)
{
	std::ranges::for_each(level.Cameras, [this](const CameraDesc& camera) { AddCamera(camera); });
	if (level.bImportSceneCameras)
	{
		std::ranges::for_each(scene.Cameras, [this](const CameraDesc& camera) { AddCamera(camera); });
	}

	const bool bGetComponents = static_cast<bool>(m_scene->Cameras.GetComponents().empty());
	if (bGetComponents)
	{
		AddCamera(CameraDesc{});
	}

	const bool bActiveCameraAtOrAboveLimit = level.ActiveCamera >= m_scene->Cameras.GetComponents().size();
	if (bActiveCameraAtOrAboveLimit)
	{
		throw Diagnostics::Error("The camera the level opens with does not exist.");
	}

	EditScene().ActiveCamera = level.ActiveCamera;
}

void GameWorldState::AddLight(SceneLightDesc light)
{
	NormalizeLightTransform(light);
	EditScene().Lights.Add({CreateEntity(), std::move(light)});
}

// Static meshes come before skeletal ones. The level's overrides are sorted by scene record.
void GameWorldState::AddMeshes(const LevelDesc& level, const SceneDesc& scene, std::stop_token stop)
{
	const bool bHasSourceRecord = !level.Objects.empty() && level.Objects.back().SourceRecord >= scene.Instances.size();
	if (bHasSourceRecord)
	{
		throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
	}

	const auto fallbackMaterial = static_cast<std::uint32_t>(scene.MaterialAssetReferences.size());
	for (const SceneMeshKind kind : {SceneMeshKind::Static, SceneMeshKind::Skeletal})
	{
		std::span<const LevelObjectOverride> overrides = level.Objects;
		const bool bSkeletal = kind == SceneMeshKind::Skeletal;
		for (std::uint32_t record = 0; record < scene.Instances.size(); ++record)
		{
			const bool bStopRequested = stop.stop_requested();
			if (bStopRequested)
			{
				throw Diagnostics::Error("Scene load cancelled during world construction.");
			}

			const SceneInstanceDesc& instance = scene.Instances[record];
			const SceneMeshReference& resource = scene.MeshAssetReferences[instance.MeshAssetIndex];
			const bool bHasOverride = !overrides.empty() && overrides.front().SourceRecord == record;
			const LevelObjectOverride* saved = bHasOverride ? &overrides.front() : nullptr;
			overrides = overrides.subspan(bHasOverride ? 1 : 0);

			const bool bMeshAssetKindDiffers = resource.MeshAssetKind != kind;
			if (bMeshAssetKindDiffers)
			{
				continue;
			}

			WorldMeshReadData mesh{
				.Entity = CreateEntity(),
				.LocalTransform = saved ? saved->LocalTransform : Transform(DirectX::XMLoadFloat4x4(&instance.WorldTransform)),
				.Material = saved ? ResolveSceneObjectMaterial(scene, *saved) : MaterialHandle(instance.MaterialAssetIndex),
				.MeshAssetId = resource.MeshAssetId,
				.Kind = kind,
				.bVisible = saved ? saved->bVisible : true};

			const MeshInstance binding{
				.SourceInstanceId = instance.SourceInstanceId,
				.SourceNodeIndex = instance.SourceNodeIndex,
				.SourceRecord = record,
				.SkeletonAssetId = bSkeletal ? scene.SkeletonRefs[instance.SkeletonRefIndex] : Assets::InvalidAssetId,
				.MeshResourceIndex = instance.MeshAssetIndex};
			AddMesh(std::move(mesh), binding, fallbackMaterial);
		}
	}
}

// A mesh without a material takes the slot after the scene's materials, which holds the default material.
void GameWorldState::AddMesh(WorldMeshReadData mesh, MeshInstance binding, std::uint32_t fallbackMaterial)
{
	const std::uint32_t material = mesh.Material.IsValid() ? mesh.Material.GetIndex() : fallbackMaterial;
	const bool bMaterialMatches = material == m_materials.Values.size();
	if (bMaterialMatches)
	{
		m_materials.Values.emplace_back();
	}

	mesh.Material = MaterialHandle(material, m_materials.Generation);
	m_scene->Meshes.Add(std::move(mesh));
	m_meshBindings.push_back(binding);
}
