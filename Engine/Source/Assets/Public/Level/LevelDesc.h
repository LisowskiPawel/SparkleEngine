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
	std::vector<CameraDesc> cameras;
	// The camera the level opens with, counted over its own cameras and then those imported from the scene asset.
	std::uint32_t activeCamera = 0;
	std::optional<SceneSkyDesc> sky;
	std::vector<SceneLightDesc> lights;
	std::filesystem::path sceneAsset;
	bool bImportSceneCameras = true;
	bool bImportSceneLights = true;
	std::vector<LevelObjectOverride> objects;
};
