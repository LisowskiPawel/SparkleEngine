// Captures the level description a save writes from the current world state.

#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"

LevelDesc GameWorldState::CaptureLevelSave(const LevelDesc& document) const
{
	LevelDesc description{.Name = document.Name, .SourcePath = document.SourcePath, .ActiveCamera = m_scene->ActiveCamera, .Sky = m_scene->Sky, .SceneAsset = document.SceneAsset};

	// A saved level owns its cameras and lights, so those of the scene asset are not added again.
	description.bImportSceneCameras = description.SceneAsset.empty();
	description.bImportSceneLights = description.SceneAsset.empty();

	const std::span<const WorldCameraReadData> cameras = m_scene->Cameras.GetComponents();
	const auto cameraCount = cameras.size();
	description.Cameras.reserve(cameraCount);
	for (const WorldCameraReadData& camera : cameras)
	{
		description.Cameras.push_back(camera.Description);
	}

	const std::span<const WorldLightReadData> lights = m_scene->Lights.GetComponents();
	const auto lightCount = lights.size();
	description.Lights.reserve(lightCount);
	for (const WorldLightReadData& light : lights)
	{
		description.Lights.push_back(light.Description);
	}

	const std::span<const WorldMeshReadData> meshes = m_scene->Meshes.GetComponents();
	const auto meshCount = meshes.size();
	description.Objects.reserve(meshCount);
	for (std::size_t index = 0; index < meshes.size(); ++index)
	{
		const WorldMeshReadData& mesh = meshes[index];
		const MeshInstance& source = m_meshBindings[index];
		const std::uint32_t material = mesh.Material.GetIndex();
		description.Objects.push_back(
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
