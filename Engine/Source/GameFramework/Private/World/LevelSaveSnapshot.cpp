// Captures the level description a save writes from the current world state.

#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"

namespace ECS
{
	LevelDesc GameWorldState::CaptureLevelSave(const LevelDesc& document) const
	{
		const auto camera = m_scene->ActiveCamera;
		const auto& cameraDesc = m_scene->Cameras.GetComponents()[camera].Description;
		LevelDesc description{.name = document.name, .sourcePath = document.sourcePath, .camera = cameraDesc, .sky = m_scene->Sky, .sceneAsset = document.sceneAsset};
		// Camera 0 is the level's own camera; the scene-asset cameras follow it.
		if (camera != 0)
		{
			description.sceneCamera = camera - 1;
		}
		// A saved level owns its lights, so the scene asset's lights are not added again.
		description.bImportSceneLights = description.sceneAsset.empty();

		const auto lights = m_scene->Lights.GetComponents();
		description.lights.reserve(lights.size());
		for (const auto& light : lights)
		{
			description.lights.push_back(light.Description);
		}
		const auto meshes = m_scene->Meshes.GetComponents();
		description.objects.reserve(meshes.size());
		for (std::size_t index = 0; index < meshes.size(); ++index)
		{
			const auto& mesh = meshes[index];
			const auto& source = m_meshBindings[index];
			const auto material = mesh.Material.GetIndex();
			const auto materialSource = material < m_materialSources.size() ? m_materialSources[material] : Assets::InvalidAssetId;
			description.objects.push_back(
				{
					.SourceInstance = source.SourceInstanceId,
					.SourceNode = source.SourceNodeIndex,
					.SourceRecord = source.SourceRecord,
					.MeshAssetId = mesh.MeshAssetId,
					.LocalTransform = mesh.LocalTransform,
					.Material = materialSource,
					.bVisible = mesh.bVisible
				});
		}
		return description;
	}
}
