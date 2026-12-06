#include "PCH.h"

#include "Gltf/Materials/GltfMaterialImporter.h"

#include "Gltf/Materials/GltfMaterialTextureMapper.h"
#include "Gltf/Materials/GltfMaterialPropertyMapper.h"
#include "Types/ImportedScene.h"

#include <cgltf.h>

#include <utility>

namespace GltfMaterialImporter
{
	void ImportMaterials(const cgltf_data& data, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene)
	{
		for (cgltf_size materialIndex = 0; materialIndex < data.materials_count; ++materialIndex)
		{
			const cgltf_material& sourceMaterial = data.materials[materialIndex];
			const auto importedIndex = static_cast<ImportedMaterialIndex>(materialIndex);
			ImportedMaterial material;
			GltfMaterialPropertyMapper::Apply(sourceMaterial, importedIndex, material);
			GltfMaterialTextureMapper::Apply(sourceMaterial, importedIndex, sourceDirectory, material);
			importedScene.materials.push_back(std::move(material));
		}
	}
}
