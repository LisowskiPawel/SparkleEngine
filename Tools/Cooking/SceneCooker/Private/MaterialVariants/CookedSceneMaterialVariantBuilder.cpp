#include "PCH.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneMetadataRecords.h"

#include "MaterialVariants/CookedSceneMaterialVariantBuilder.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cstring>

namespace CookedSceneMaterialVariantBuilder
{
	static Assets::CookedSceneMaterialVariantMappingRecord BuildMappingRecord(const Assets::CookedSceneManifest& manifest, const ImportedMaterialVariantMapping& importedMapping)
	{
		if (importedMapping.variantIndex >= manifest.materialVariants.size())
		{
			throw Diagnostics::Error("Imported material variant mapping references a variant outside the cooked variant set.");
		}

		if (importedMapping.materialIndex >= manifest.materialAssetReferences.size())
		{
			throw Diagnostics::Error("Imported material variant mapping references a material outside the cooked material set.");
		}

		if (importedMapping.primitiveIndex >= manifest.meshAssetReferences.size())
		{
			throw Diagnostics::Error("Imported material variant mapping references a primitive outside the cooked mesh set.");
		}

		return {.meshAssetIndex = importedMapping.primitiveIndex, .variantIndex = importedMapping.variantIndex, .materialAssetIndex = importedMapping.materialIndex};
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
			outBuild.manifest.materialVariantMappings.push_back(BuildMappingRecord(outBuild.manifest, importedMapping));
		}
	}
}
