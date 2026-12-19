#pragma once

#include "Assets/Public/Level/LevelObjectOverride.h"
#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <vector>

inline constexpr auto kUseLevelCamera = (std::numeric_limits<std::uint32_t>::max)();

struct LevelDesc
{
	std::string name;
	CameraDesc cameraDesc;
	std::optional<SceneSkyDesc> sky;
	std::vector<SceneLightDesc> lights;
	std::filesystem::path sceneAsset;
	bool bImportSceneLights = true;
	std::optional<std::uint32_t> sceneCamera;
	std::vector<LevelObjectOverride> objects;
};
