#pragma once

#include <span>

struct LevelDesc;

namespace ECS
{
	struct SceneMeshInstanceData;
}

namespace Assets
{
	struct LoadedSceneManifest;

	void ValidateSceneCamera(const LevelDesc& description, const LoadedSceneManifest& manifest);
	void ApplySceneObjectOverrides(const LevelDesc& description, const LoadedSceneManifest& manifest, std::span<ECS::SceneMeshInstanceData> meshes);
	void KeepChangedSceneObjects(LevelDesc& description, const LoadedSceneManifest& manifest);
}
