#pragma once

#include <cstdint>
#include <limits>

using SceneMeshAssetIndex = std::uint32_t;
using SceneMeshInstanceGroupIndex = std::uint32_t;

inline constexpr SceneMeshAssetIndex kInvalidSceneMeshAssetIndex = (std::numeric_limits<SceneMeshAssetIndex>::max)();
inline constexpr SceneMeshInstanceGroupIndex kInvalidSceneMeshInstanceGroupIndex = (std::numeric_limits<SceneMeshInstanceGroupIndex>::max)();
