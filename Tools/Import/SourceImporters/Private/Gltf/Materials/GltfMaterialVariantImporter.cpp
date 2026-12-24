#include "Gltf/Materials/GltfMaterialVariantImporter.h"
#include "Types/ImportedScene.h"
#include "Types/ImportedSceneName.h"

#include <cgltf.h>

#include <span>

// cgltf admits variant names and indices and material references; the cooked manifest rejects mappings without geometry.
void ImportGltfMaterialVariants(const cgltf_data& data, ImportedScene& importedScene)
{
	for (const cgltf_material_variant& source : std::span(data.variants, data.variants_count))
	{
		const auto index = importedScene.materialVariants.size();
		WriteImportedSceneName(importedScene.materialVariants.emplace_back().name, source.name, "glTF material variant", index);
	}

	for (std::uint32_t meshIndex = 0; meshIndex < data.meshes_count; ++meshIndex)
	{
		const cgltf_mesh& mesh = data.meshes[meshIndex];
		for (std::uint32_t primitiveIndex = 0; primitiveIndex < mesh.primitives_count; ++primitiveIndex)
		{
			const auto importedPrimitive = importedScene.FindMeshPrimitive(meshIndex, primitiveIndex);
			for (const cgltf_material_mapping& mapping : std::span(mesh.primitives[primitiveIndex].mappings, mesh.primitives[primitiveIndex].mappings_count))
			{
				importedScene.materialVariantMappings.push_back(
					{
						.meshAssetIndex = importedPrimitive,
						.variantIndex = static_cast<std::uint32_t>(mapping.variant),
						.materialAssetIndex = static_cast<ImportedMaterialIndex>(cgltf_material_index(&data, mapping.material))
					});
			}
		}
	}
}
