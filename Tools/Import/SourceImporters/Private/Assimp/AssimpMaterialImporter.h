#pragma once

#include <filesystem>

struct aiScene;
struct ImportedScene;

namespace AssimpMaterialImporter
{
	void ImportMaterials(const aiScene& scene, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene);
}
