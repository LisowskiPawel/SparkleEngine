// Turns imported materials into the material descriptions the runtime loads.

#include "MaterialCooker/Public/MaterialCooker.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "SourceImporters/Public/Types/ImportedMaterial.h"
#include "TextureCookRequestBuilder.h"

static Assets::MaterialTextureReference BuildTextureReference(const ImportedTextureSource& texture)
{
	const auto request = BuildTextureCookRequest(texture);
	const auto cookedPath = request.outputPath.lexically_relative(Filesystem::GetCookedAssetRootPath());
	return {.texturePath = cookedPath.generic_string(), .textureGroup = request.policy.textureGroup, .mapping = texture.mapping};
}

std::vector<MaterialDesc> MaterialCooker::BuildMaterials(std::span<const ImportedMaterial> materials)
{
	std::vector<MaterialDesc> descriptions;
	descriptions.reserve(materials.size());
	for (const ImportedMaterial& imported : materials)
	{
		auto& material = descriptions.emplace_back();
		material.properties = imported.properties;
		material.textureReferences.reserve(imported.textureSources.size());
		for (const ImportedTextureSource& texture : imported.textureSources)
		{
			auto reference = BuildTextureReference(texture);
			material.textureReferences.push_back(std::move(reference));
		}
	}

	return descriptions;
}
