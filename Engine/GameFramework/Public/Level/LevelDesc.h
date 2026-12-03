#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"
#include "GameFramework/Public/Level/LevelObjectOverride.h"
#include "GameFramework/Public/Scene/Camera/CameraDesc.h"
#include "GameFramework/Public/Scene/Lighting/SceneLightDesc.h"
#include "GameFramework/Public/Scene/Sky/SceneSkyDesc.h"

#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <vector>

inline constexpr auto kUseLevelCamera = (std::numeric_limits<std::uint32_t>::max)();

struct SPARKLE_ENGINE_API LevelDesc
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
