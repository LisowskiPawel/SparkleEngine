// Builds the world state of one level from its description and loaded scene.

#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"
#include "SceneLoading/LoadedScene.h"

#include <utility>

namespace ECS
{
	GameWorldState::GameWorldState(const LevelDesc& level, LoadedScene&& loaded, Assets::AssetLoadBudget& budget, std::uint32_t sceneIdentity, std::stop_token stop) :
	    m_meshResources(std::move(loaded.meshes)),
	    m_materials{std::move(loaded.materials), sceneIdentity}
	{
		const SceneDesc& scene = loaded.description;
		CameraDesc levelCamera = level.camera;
		levelCamera.name = "Scene Camera";
		AddCamera(std::move(levelCamera), true);
		for (const auto& light : level.lights)
		{
			AddLight(SceneLightDesc(light));
		}

		const auto meshCount = scene.instances.size();
		budget.Reserve(meshCount, sizeof(WorldMeshReadData) + sizeof(MeshInstance) + sizeof(MeshFrame));
		m_scene->Meshes.Reserve(meshCount);
		m_meshBindings.reserve(meshCount);
		m_meshFrame.reserve(meshCount);
		AddMeshes(level, scene, stop);
		m_materialSources = scene.materialAssetReferences;

		budget.Reserve(scene.cameras.size(), sizeof(WorldCameraReadData));
		AddSceneCameras(level, scene);
		if (level.bImportSceneLights)
		{
			budget.Reserve(scene.lights.size(), sizeof(WorldLightReadData));
			for (const auto& light : scene.lights)
			{
				AddLight(SceneLightDesc(light));
			}
		}

		m_animationEvaluation.Prepare(m_scene->Meshes.GetComponents(), m_meshBindings, std::move(loaded.animations), std::move(loaded.skeletons), sceneIdentity);
		m_scene->Sky = level.sky;
	}

	// The camera a level selects keeps its scene name and takes the pose the level saved for it.
	void GameWorldState::AddSceneCameras(const LevelDesc& level, const SceneDesc& scene)
	{
		for (std::uint32_t index = 0; index < scene.cameras.size(); ++index)
		{
			const bool bActive = level.sceneCamera == index;
			CameraDesc camera = bActive ? level.camera : scene.cameras[index];
			camera.name = scene.cameras[index].name;
			AddCamera(std::move(camera), bActive);
		}
	}
}
