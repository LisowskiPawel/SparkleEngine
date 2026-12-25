// The upscaling choices a user can select, named for the settings that store them and the tools that show them.

#pragma once

#include <cstdint>

enum class UpscalerProviderKind : std::uint8_t
{
	Linear = 0,
	NvidiaDlss = 1
};

constexpr bool IsValidConsoleVariableValue(UpscalerProviderKind value) noexcept
{
	return value == UpscalerProviderKind::Linear || value == UpscalerProviderKind::NvidiaDlss;
}

enum class UpscalerQualityMode : std::uint8_t
{
	NativeAA = 0,
	Quality = 1,
	Balanced = 2,
	Performance = 3,
	UltraPerformance = 4
};
