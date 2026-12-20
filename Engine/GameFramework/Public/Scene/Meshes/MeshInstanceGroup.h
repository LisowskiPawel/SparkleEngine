#pragma once

#include <cstdint>
#include <limits>

using SceneMeshInstanceGroupIndex = std::uint32_t;

inline constexpr SceneMeshInstanceGroupIndex kInvalidSceneMeshInstanceGroupIndex = (std::numeric_limits<SceneMeshInstanceGroupIndex>::max)();
