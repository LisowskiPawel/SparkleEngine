#include "Level/LevelWorldProjection.h"
#include "World/GameWorldState.h"
#include "World/Resources/LevelResources.h"
#include "World/WorldReadView.h"

static void CaptureActiveCamera(LevelDesc& description, const WorldReadView& view)
{
	const auto* active = view.GetActiveCamera();
	if (!active)
	{
		return;
	}

	description.cameraDesc = active->Description;
	const auto index = active - view.GetCameras().data();
	if (index != 0)
	{
		description.sceneCamera = static_cast<std::uint32_t>(index - 1);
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
	const auto meshes = view.GetMeshes();
	const auto bindings = state.GetMeshBindings();
	description.objects.reserve(meshes.size());
	for (std::size_t index = 0; index < meshes.size(); ++index)
	{
		const auto& mesh = meshes[index];
		const auto& identity = bindings[index].Source;
		description.objects.push_back(
			{
				.SourceInstance = identity.SourceInstanceId,
				.SourceNode = identity.SourceNodeIndex,
				.SourceRecord = identity.SourceRecord,
				.MeshAssetId = mesh.MeshAssetId,
				.LocalTransform = mesh.LocalTransform,
				.Material = resources.GetMaterialSource(mesh.Material),
				.bVisible = mesh.bVisible
			});
	}
	return description;
}
