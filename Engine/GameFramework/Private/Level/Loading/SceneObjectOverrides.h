#pragma once

#include <cstdint>
#include <optional>
#include <span>

struct LevelDesc;
struct LevelObjectOverride;

namespace ECS
{
	struct SceneMeshInstanceData;
}

namespace Assets
{
	struct LoadedSceneManifest;

	void ValidateSceneCamera(std::optional<std::uint32_t> sceneCamera, const LoadedSceneManifest& manifest);
	void ApplySceneObjectOverrides(std::span<const LevelObjectOverride> objects, const LoadedSceneManifest& manifest, std::span<ECS::SceneMeshInstanceData> meshes);
	void KeepChangedSceneObjects(LevelDesc& description, const LoadedSceneManifest& manifest);
}
