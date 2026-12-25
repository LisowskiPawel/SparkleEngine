// Describes one authored level: what it shows and how it differs from its scene asset.

#pragma once

#include "Assets/Public/Level/LevelObjectOverride.h"
#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct LevelDesc
{
	std::string name;
	// Empty for a level that has no document to save to.
	std::filesystem::path sourcePath;
	CameraDesc camera;
	// The scene-asset camera that `camera` poses; without one the level views through its own camera.
	std::optional<std::uint32_t> sceneCamera;
	std::optional<SceneSkyDesc> sky;
	std::vector<SceneLightDesc> lights;
	std::filesystem::path sceneAsset;
	bool bImportSceneLights = true;
	std::vector<LevelObjectOverride> objects;
};
