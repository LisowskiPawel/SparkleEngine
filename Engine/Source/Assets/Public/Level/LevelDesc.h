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
	std::string Name;
	// Empty for a level that has no document to save to.
	std::filesystem::path SourcePath;

	std::vector<CameraDesc> Cameras;
	// The camera the level opens with, counted over its own cameras and then those imported from the scene asset.
	std::uint32_t ActiveCamera = 0;
	std::optional<SceneSkyDesc> Sky;
	std::vector<SceneLightDesc> Lights;

	std::filesystem::path SceneAsset;
	bool bImportSceneCameras = true;
	bool bImportSceneLights = true;
	std::vector<LevelObjectOverride> Objects;
};
