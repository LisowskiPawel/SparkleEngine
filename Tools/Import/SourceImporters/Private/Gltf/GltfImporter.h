#pragma once

#include "SourceSceneImporter.h"

ImportedScene ImportGltfScene(const std::filesystem::path& filePath, const std::optional<RequiredSourceAnimation>& requiredAnimation);
