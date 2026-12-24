#pragma once

#include "SourceImporters/Public/Types/ImportedScene.h"

#include <filesystem>

ImportedScene ImportFbxScene(const std::filesystem::path& filePath);
