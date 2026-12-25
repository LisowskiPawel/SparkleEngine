// Imports glTF material properties and texture sources.

#pragma once

#include <filesystem>

struct cgltf_data;
struct ImportedScene;

void ImportGltfMaterials(const cgltf_data& data, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene);
