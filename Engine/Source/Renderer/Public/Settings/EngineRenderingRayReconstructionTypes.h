// The ray-reconstruction choices the console variable accepts.

#pragma once

#include <cstdint>

enum class EngineRayReconstructionMode : std::uint8_t
{
	Off,
	NvidiaDlssRayReconstruction,
};

constexpr bool IsValidConsoleVariableValue(EngineRayReconstructionMode value) noexcept
{
	return value == EngineRayReconstructionMode::Off || value == EngineRayReconstructionMode::NvidiaDlssRayReconstruction;
}
