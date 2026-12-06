#include "PCH.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneMetadataRecords.h"

#include "MaterialVariants/CookedSceneMaterialVariantBuilder.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cstddef>
#include <cstring>
#include <format>
#include <string_view>

namespace CookedSceneMaterialVariantBuilder
{
	static std::uint32_t ResolveCookedMeshAssetIndex(const ImportedScene& importedScene, const ImportedMaterialVariantMapping& importedMapping)
	{
		for (std::size_t primitiveIndex = 0; primitiveIndex < importedScene.meshPrimitives.size(); ++primitiveIndex)
		{
			const ImportedMeshPrimitive& primitive = importedScene.meshPrimitives[primitiveIndex];
			if (primitive.sourceMeshIndex == importedMapping.sourceMeshIndex && primitive.sourcePrimitiveIndex == importedMapping.sourcePrimitiveIndex)
			{
				return static_cast<std::uint32_t>(primitiveIndex);
			}
		}

		throw Diagnostics::Error(
		    std::format(
		        "Imported material variant mapping references source mesh {} primitive {}, but no cooked mesh asset was produced.",
		        importedMapping.sourceMeshIndex,
		        importedMapping.sourcePrimitiveIndex));
	}

	static Assets::CookedSceneMaterialVariantMappingRecord BuildMappingRecord(const ImportedScene& importedScene, const CookedSceneBuild& build, const ImportedMaterialVariantMapping& importedMapping)
	{
		if (importedMapping.variantIndex >= build.manifest.materialVariants.size())
		{
			throw Diagnostics::Error("Imported material variant mapping references a variant outside the cooked variant set.");
		}

		if (importedMapping.materialIndex >= build.outputs.materialAssets.size())
		{
			throw Diagnostics::Error("Imported material variant mapping references a material outside the cooked material set.");
		}

		return {.meshAssetIndex = ResolveCookedMeshAssetIndex(importedScene, importedMapping), .variantIndex = importedMapping.variantIndex, .materialAssetIndex = importedMapping.materialIndex};
	}

	void BuildMaterialVariants(const ImportedScene& importedScene, CookedSceneBuild& outBuild)
	{
		outBuild.manifest.materialVariants.reserve(importedScene.materialVariants.size());
		outBuild.manifest.materialVariantMappings.reserve(importedScene.materialVariantMappings.size());

		for (const ImportedMaterialVariant& importedVariant : importedScene.materialVariants)
		{
			if (importedVariant.name.empty() || importedVariant.name.size() >= Assets::kCookedSceneMaterialVariantNameCapacity)
			{
				throw Diagnostics::Error("Imported material variant has an invalid name.");
			}
			Assets::CookedSceneMaterialVariantRecord record;
			std::memcpy(record.name, importedVariant.name.data(), importedVariant.name.size());
			outBuild.manifest.materialVariants.push_back(record);
		}

		for (const ImportedMaterialVariantMapping& importedMapping : importedScene.materialVariantMappings)
		{
			outBuild.manifest.materialVariantMappings.push_back(BuildMappingRecord(importedScene, outBuild, importedMapping));
		}
	}
}
