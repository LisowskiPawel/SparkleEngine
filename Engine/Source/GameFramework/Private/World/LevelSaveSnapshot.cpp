// Captures the level description a save writes from the current world state.

#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"

LevelDesc GameWorldState::CaptureLevelSave(const LevelDesc& document) const
{
	LevelDesc description{.name = document.name, .sourcePath = document.sourcePath, .activeCamera = m_scene->ActiveCamera, .sky = m_scene->Sky, .sceneAsset = document.sceneAsset};
	// A saved level owns its cameras and lights, so those of the scene asset are not added again.
	description.bImportSceneCameras = description.sceneAsset.empty();
	description.bImportSceneLights = description.sceneAsset.empty();

	const std::span<const WorldCameraReadData> cameras = m_scene->Cameras.GetComponents();
	description.cameras.reserve(cameras.size());
	for (const WorldCameraReadData& camera : cameras)
	{
		description.cameras.push_back(camera.Description);
	}

	const std::span<const WorldLightReadData> lights = m_scene->Lights.GetComponents();
	description.lights.reserve(lights.size());
	for (const WorldLightReadData& light : lights)
	{
		description.lights.push_back(light.Description);
	}

	const std::span<const WorldMeshReadData> meshes = m_scene->Meshes.GetComponents();
	description.objects.reserve(meshes.size());
	for (std::size_t index = 0; index < meshes.size(); ++index)
	{
		const WorldMeshReadData& mesh = meshes[index];
		const MeshInstance& source = m_meshBindings[index];
		const std::uint32_t material = mesh.Material.GetIndex();
		description.objects.push_back(
			{.SourceInstance = source.SourceInstanceId,
				.SourceNode = source.SourceNodeIndex,
				.SourceRecord = source.SourceRecord,
				.MeshAssetId = mesh.MeshAssetId,
				.LocalTransform = mesh.LocalTransform,
				// The default material has no source asset.
				.Material = material < m_materialSources.size() ? m_materialSources[material] : Assets::InvalidAssetId,
				.bVisible = mesh.bVisible});
	}
	return description;
}
