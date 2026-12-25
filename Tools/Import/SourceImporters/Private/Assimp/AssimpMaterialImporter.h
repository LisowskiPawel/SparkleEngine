// Imports material properties and texture sources from an Assimp scene.

#pragma once

#include <filesystem>

struct aiScene;
struct ImportedScene;

void ImportAssimpMaterials(const aiScene& scene, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene);
