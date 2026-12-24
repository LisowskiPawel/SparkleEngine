#include "MaterialCooker/Public/MaterialCooker.h"
#include "MaterialCooker/Public/CookedMaterialAssetBuild.h"
#include "Assets/Public/Cooked/CookedMaterialAsset.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <limits>

static void WriteTextureReferences(Files::BinaryFileWriter& output, const std::vector<Assets::CookedTextureReference>& references)
{
	for (const Assets::CookedTextureReference& reference : references)
	{
		if (reference.texturePath.size() > (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error("Cooked material texture reference path is too large to serialize.");
		}

		const Assets::CookedTextureReferenceRecord record{
			.texturePathByteCount = static_cast<std::uint32_t>(reference.texturePath.size()),
			.textureGroup = reference.textureGroup,
			.mapping = reference.mapping
		};
		output.WriteValue(record);
	}

	for (const Assets::CookedTextureReference& reference : references)
	{
		output.WriteBytes(reference.texturePath.data(), reference.texturePath.size());
	}
}

void MaterialCooker::WriteMaterialAsset(const CookedMaterialAssetBuild& materialAsset, const std::filesystem::path& outputPath)
{
	if (materialAsset.textureReferences.size() > (std::numeric_limits<std::uint32_t>::max)())
	{
		throw Diagnostics::Error("Cooked material has too many texture references to serialize.");
	}

	const Assets::CookedMaterialAssetHeader header{.textureReferenceCount = static_cast<std::uint32_t>(materialAsset.textureReferences.size()), .properties = materialAsset.properties};
	Files::BinaryFileWriter output(outputPath);
	output.WriteValue(header);
	WriteTextureReferences(output, materialAsset.textureReferences);
	output.Close();
}
