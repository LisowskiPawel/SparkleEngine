#include "Level/LevelWorldProjection.h"
#include "World/ECS/Components/EditorComponents.h"
#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"
#include "World/WorldReadView.h"

#include <algorithm>

static void CaptureActiveCamera(LevelDesc& description, const WorldReadView& view)
{
	const auto cameras = view.GetCameras();
	const auto active = std::ranges::find(cameras, true, &WorldCameraReadData::bActive);
	if (active == cameras.end())
	{
		return;
	}

	description.cameraDesc = active->Description;
	if (active != cameras.begin())
	{
		description.sceneCamera = static_cast<std::uint32_t>(active - cameras.begin() - 1);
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
	CaptureActiveCamera(description, view);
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
