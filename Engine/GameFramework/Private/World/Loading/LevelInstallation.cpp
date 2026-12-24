#include "World/GameWorldState.h"

#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Level/LevelDesc.h"
#include "Assets/Translators/SceneAssetObjectTranslator.h"
#include "Level/Loading/SceneLoadPackage.h"

#include <utility>

namespace ECS
{
	GameWorldState::GameWorldState(
		const LevelDesc& level,
		Assets::CookedSceneManifest&& manifest,
		Assets::SceneLoadPackage&& package,
		Assets::CookedAssetAllocationBudget& budget,
		std::uint32_t sceneIdentity,
		std::stop_token stop) :
		m_meshResources(std::move(package.meshResources)),
		m_materials{std::move(package.materials), sceneIdentity}
	{
		AddCamera({.name = "Scene Camera", .desc = level.cameraDesc}, true);
		for (const auto& light : level.lights)
		{
			AddLight(SceneLightDesc(light));
		}
		const auto meshCount = manifest.instances.size();
		budget.Reserve(meshCount, sizeof(WorldMeshReadData) + sizeof(MeshInstance) + sizeof(MeshFrame));
		m_scene->Meshes.Reserve(meshCount);
		m_meshBindings.reserve(meshCount);
		m_meshFrame.reserve(meshCount);
		AddMeshes(level, manifest, stop);
		m_materialSources = std::move(manifest.materialAssetReferences);

		budget.Reserve(manifest.cameras.size(), sizeof(WorldCameraReadData) + sizeof(Assets::CookedSceneCameraRecord));
		const auto selectedCamera = level.sceneCamera.value_or(0);
		for (std::size_t index = 0; index < manifest.cameras.size(); ++index)
		{
			auto camera = Assets::BuildSceneAssetCamera(manifest.cameras[index]);
			const bool bActive = index == selectedCamera;
			if (bActive && level.sceneCamera)
			{
				camera.desc = level.cameraDesc;
			}
			AddCamera(std::move(camera), bActive);
		}
		if (level.bImportSceneLights)
		{
			budget.Reserve(manifest.lights.size(), sizeof(WorldLightReadData) + sizeof(Assets::CookedSceneLightRecord));
			for (const auto& light : manifest.lights)
			{
				AddLight(Assets::BuildSceneAssetLight(light));
			}
		}

		m_animationEvaluation.Prepare(m_scene->Meshes.GetComponents(), m_meshBindings, std::move(package.animations), std::move(package.skeletons), sceneIdentity);
		m_scene->Sky = level.sky;
	}
}
