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
	struct CookedSceneManifest;

	void ValidateSceneCamera(std::optional<std::uint32_t> sceneCamera, const CookedSceneManifest& manifest);
	void ApplySceneObjectOverrides(std::span<const LevelObjectOverride> objects, const CookedSceneManifest& manifest, std::span<ECS::SceneMeshInstanceData> meshes);
	void KeepChangedSceneObjects(LevelDesc& description, const CookedSceneManifest& manifest);
}
