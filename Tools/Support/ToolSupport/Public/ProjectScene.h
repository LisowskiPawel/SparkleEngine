// Authored inputs shared by source discovery and cooking. A level can have no imported scene.

#pragma once

#include "Assets/Public/Scene/Animation/RequiredSourceAnimation.h"

#include <filesystem>
#include <optional>
#include <string>

struct ProjectScene final
{
	std::string levelId;
	std::filesystem::path sourcePath;
	std::filesystem::path levelPath;
	std::filesystem::path recipePath;
	std::optional<RequiredSourceAnimation> requiredAnimation;
};

ProjectScene ReadProjectScene(const std::filesystem::path& levelPath);
