#pragma once

#include "Types/ImportedScene.h"

#include <filesystem>

ImportedScene ImportGltfScene(const std::filesystem::path& filePath);
