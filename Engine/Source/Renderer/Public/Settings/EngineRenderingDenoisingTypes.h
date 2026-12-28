// The lighting denoisers a user can select, named for the settings that store them and the tools that show them.

#pragma once

#include <cstdint>

enum class LightingDenoiserKind : std::uint8_t
{
	Linear = 0,
	NvidiaDlssRayReconstruction = 1
};

constexpr bool IsValidConsoleVariableValue(LightingDenoiserKind value) noexcept
{
	return value <= LightingDenoiserKind::NvidiaDlssRayReconstruction;
}
