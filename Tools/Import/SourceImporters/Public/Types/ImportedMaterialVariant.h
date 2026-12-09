#pragma once

#include "ImportedSceneIndices.h"

#include <cstdint>
#include <limits>
#include <string>

using ImportedMaterialVariantIndex = std::uint32_t;

constexpr ImportedMaterialVariantIndex kInvalidImportedMaterialVariantIndex = (std::numeric_limits<ImportedMaterialVariantIndex>::max)();

struct ImportedMaterialVariant
{
	std::string name;
};

struct ImportedMaterialVariantMapping
{
	ImportedMeshPrimitiveIndex primitiveIndex = kInvalidImportedMeshPrimitiveIndex;
	ImportedMaterialVariantIndex variantIndex = kInvalidImportedMaterialVariantIndex;
	ImportedMaterialIndex materialIndex = kInvalidImportedMaterialIndex;
};
