#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"

namespace ECS
{
	LevelDesc GameWorldState::CaptureLevelSave(const LevelDesc& document) const
	{
		LevelDesc description{.name = document.name, .cameraDesc = document.cameraDesc, .sky = m_scene->Sky, .sceneAsset = document.sceneAsset};
		if (!description.sceneAsset.empty())
		{
			description.sceneCamera = kUseLevelCamera;
			description.bImportSceneLights = false;
		}
		const auto camera = m_scene->ActiveCamera;
		if (camera != EntityId::InvalidSlot)
		{
			description.cameraDesc = m_scene->Cameras.GetComponents()[camera].Description;
			if (camera != 0)
			{
				description.sceneCamera = camera - 1;
			}
		}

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
			const auto materialSource = material < m_materialSources.size() ? m_materialSources[material] : Assets::InvalidCookedAssetId;
			description.objects.push_back(
			    {.SourceInstance = source.SourceInstanceId,
			        .SourceNode = source.SourceNodeIndex,
			        .SourceRecord = source.SourceRecord,
			        .MeshAssetId = mesh.MeshAssetId,
			        .LocalTransform = mesh.LocalTransform,
			        .Material = materialSource,
			        .bVisible = mesh.bVisible});
		}
		return description;
	}
}
