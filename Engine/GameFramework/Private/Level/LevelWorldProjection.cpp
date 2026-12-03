#include "PCH.h"
#include "Level/LevelWorldProjection.h"
#include "World/ECS/Components/EditorComponents.h"
#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"
#include "World/WorldReadView.h"

#include <algorithm>

static void CaptureActiveCamera(LevelDesc& description, const ECS::GameWorldState& state)
{
	const EntityId entity = state.GetActiveCamera();
	const auto camera = state.ReadCamera(entity);
	if (!camera)
	{
		return;
	}

	description.cameraDesc = camera->desc;
	const auto importedCameras = state.GetCameraEntities().subspan(1);
	const auto imported = std::ranges::find(importedCameras, entity);
	if (imported != importedCameras.end())
	{
		description.sceneCamera = static_cast<std::uint32_t>(imported - importedCameras.begin());
	}
}

LevelDesc CaptureLevelWorldState(const LevelDesc& document, const WorldReadView& view, const ECS::GameWorldState& state, const LevelResources& resources)
{
	LevelDesc description{.name = document.name, .cameraDesc = document.cameraDesc, .sky = view.GetSkyEnvironment(), .sceneAsset = document.sceneAsset};
	if (!description.sceneAsset.empty())
	{
		description.sceneCamera = kUseLevelCamera;
		description.bImportSceneLights = false;
	}
	CaptureActiveCamera(description, state);
	description.lights.reserve(view.GetLights().size());
	for (const WorldLightReadData& light : view.GetLights())
	{
		description.lights.push_back(light.Description);
	}
	description.objects.reserve(view.GetMeshes().size());
	for (const WorldMeshReadData& mesh : view.GetMeshes())
	{
		const auto& identity = state.GetMeshSourceIdentity(mesh.Entity);
		description.objects.push_back(
		    {.SourceInstance = identity.SourceInstanceId,
		        .SourceNode = identity.SourceNodeIndex,
		        .SourceRecord = identity.SourceRecord,
		        .MeshAssetId = mesh.MeshAssetId,
		        .LocalTransform = mesh.LocalTransform,
		        .Material = resources.GetMaterialSource(mesh.Material),
		        .bVisible = mesh.bVisible});
	}
	return description;
}
