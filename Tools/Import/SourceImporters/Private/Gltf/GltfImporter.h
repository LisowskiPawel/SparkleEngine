#pragma once

#include "SourceSceneImporter.h"

ImportedScene ImportGltfScene(const std::filesystem::path& filePath, std::optional<RequiredSourceAnimation> requiredAnimation);
