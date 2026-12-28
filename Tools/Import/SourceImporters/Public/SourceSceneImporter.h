// Imports a source scene file in the format its publisher ships.

#pragma once

#include "SourceImporters/Public/ImportedScene.h"
#include "SceneRecipe/Public/SceneImportSettings.h"

#include <filesystem>

ImportedScene ImportSourceScene(const std::filesystem::path& filePath, const SceneImportSettings& settings);

// Embedded images are intermediate copies. Their source is the scene file.
bool IsEmbeddedImage(const std::filesystem::path& path);
