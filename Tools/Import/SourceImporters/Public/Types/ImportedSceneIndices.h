#pragma once

#include <cstdint>
#include <limits>

using ImportedMaterialIndex = std::uint32_t;
using ImportedMeshPrimitiveIndex = std::uint32_t;

constexpr ImportedMeshPrimitiveIndex kInvalidImportedMeshPrimitiveIndex = (std::numeric_limits<ImportedMeshPrimitiveIndex>::max)();
