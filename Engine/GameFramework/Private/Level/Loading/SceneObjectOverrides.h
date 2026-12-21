#pragma once

#include <cstdint>
#include <optional>
#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"

struct LevelDesc;
struct LevelObjectOverride;

namespace Assets
{
	struct CookedSceneManifest;

	void ValidateSceneCamera(std::optional<std::uint32_t> sceneCamera, const CookedSceneManifest& manifest);
	MaterialHandle ResolveSceneObjectMaterial(const CookedSceneManifest& manifest, const LevelObjectOverride& object);
	void KeepChangedSceneObjects(LevelDesc& description, const CookedSceneManifest& manifest);
}
