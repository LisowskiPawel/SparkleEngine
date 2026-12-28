// Decides which Showcase scenes one cook run covers.

#pragma once

#include "Assets/Public/Scene/Animation/RequiredSourceAnimation.h"
#include "CookRecord.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct SceneCookEntry final
{
	std::string sourceId;
	std::filesystem::path sourcePath;
	std::filesystem::path sceneAsset;
	std::filesystem::path levelPath;
	std::optional<RequiredSourceAnimation> requiredAnimation;
};

struct ShowcaseCookPlan final
{
	std::filesystem::path catalogPath;
	std::vector<SceneCookEntry> scenes;
};

ShowcaseCookPlan BuildShowcaseCookPlan();
