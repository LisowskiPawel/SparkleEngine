#pragma once

#include "Types/ImportedScene.h"
#include "Assets/Public/Scene/Animation/RequiredSourceAnimation.h"

#include <filesystem>
#include <optional>

ImportedScene ImportSourceScene(const std::filesystem::path& filePath, const std::optional<RequiredSourceAnimation>& requiredAnimation);
