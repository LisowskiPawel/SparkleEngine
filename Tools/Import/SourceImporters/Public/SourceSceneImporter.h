// Imports a source scene file in the format its publisher ships.

#pragma once

#include "SourceImporters/Public/ImportedScene.h"
#include "Assets/Public/Scene/Animation/RequiredSourceAnimation.h"

#include <filesystem>
#include <optional>

ImportedScene ImportSourceScene(const std::filesystem::path& filePath, const std::optional<RequiredSourceAnimation>& requiredAnimation);

// Byte-for-byte copies of embedded images for the file-based texture cooker.
std::filesystem::path EmbeddedImageDirectory();
