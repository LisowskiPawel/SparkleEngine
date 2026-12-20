#include "Gltf/Materials/GltfMaterialVariantImporter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <cstdint>
#include <format>
#include <utility>

static void ImportVariantSet(const cgltf_data& data, ImportedScene& importedScene)
{
	importedScene.materialVariants.reserve(data.variants_count);
	for (cgltf_size variantIndex = 0; variantIndex < data.variants_count; ++variantIndex)
	{
		if (data.variants[variantIndex].name == nullptr || data.variants[variantIndex].name[0] == '\0')
		{
			throw Diagnostics::Error(std::format("glTF material variant {} has no name.", variantIndex));
		}

		ImportedMaterialVariant importedVariant;
		importedVariant.name = data.variants[variantIndex].name;
		importedScene.materialVariants.push_back(std::move(importedVariant));
	}
}

static void ImportPrimitiveMappings(const cgltf_data& data, const cgltf_primitive& primitive, std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex, ImportedScene& importedScene)
{
	if (primitive.mappings_count == 0)
	{
		return;
	}
	const auto importedPrimitive = importedScene.FindMeshPrimitive(sourceMeshIndex, sourcePrimitiveIndex);
	for (cgltf_size mappingIndex = 0; mappingIndex < primitive.mappings_count; ++mappingIndex)
	{
		const cgltf_material_mapping& mapping = primitive.mappings[mappingIndex];
		const auto materialIndex = mapping.material ? cgltf_material_index(&data, mapping.material) : importedScene.materials.size();
		if (materialIndex >= importedScene.materials.size())
		{
			throw Diagnostics::Error(std::format("glTF mesh {} primitive {} material-variant mapping {} references an unknown material.", sourceMeshIndex, sourcePrimitiveIndex, mappingIndex));
		}

		const cgltf_size sourceVariantIndex = mapping.variant;
		if (sourceVariantIndex >= importedScene.materialVariants.size())
		{
			throw Diagnostics::Error(std::format("glTF mesh {} primitive {} material-variant mapping {} references an unknown variant.", sourceMeshIndex, sourcePrimitiveIndex, mappingIndex));
		}

		ImportedMaterialVariantMapping importedMapping;
		importedMapping.primitiveIndex = importedPrimitive;
		importedMapping.variantIndex = static_cast<ImportedMaterialVariantIndex>(sourceVariantIndex);
		importedMapping.materialIndex = static_cast<ImportedMaterialIndex>(materialIndex);
		importedScene.materialVariantMappings.push_back(importedMapping);
	}
}

void GltfMaterialVariantImporter::ImportMaterialVariants(const cgltf_data& data, ImportedScene& importedScene)
{
	if (data.variants_count == 0)
	{
		return;
	}

	ImportVariantSet(data, importedScene);
	for (cgltf_size meshIndex = 0; meshIndex < data.meshes_count; ++meshIndex)
	{
		const cgltf_mesh& mesh = data.meshes[meshIndex];
		for (cgltf_size primitiveIndex = 0; primitiveIndex < mesh.primitives_count; ++primitiveIndex)
		{
			ImportPrimitiveMappings(data, mesh.primitives[primitiveIndex], static_cast<std::uint32_t>(meshIndex), static_cast<std::uint32_t>(primitiveIndex), importedScene);
		}
	}
}
