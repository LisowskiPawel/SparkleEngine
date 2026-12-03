#pragma once

#include <cstdint>
#include <limits>

using MaterialVariantIndex = std::uint32_t;
inline constexpr MaterialVariantIndex kInvalidMaterialVariantIndex = (std::numeric_limits<MaterialVariantIndex>::max)();
