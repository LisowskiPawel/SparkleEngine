#pragma once

#include "Types/ImportedScene.h"

#include <filesystem>

ImportedScene ImportFbxScene(const std::filesystem::path& filePath);
