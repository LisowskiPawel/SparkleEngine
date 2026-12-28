// Names the graphics APIs that the engine can run on.

#pragma once

#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <string_view>

enum class RhiBackendApi : std::uint8_t
{
	Unknown = 0,
	D3D12 = 1,
	Vulkan = 2,
};

SPARKLE_RHI_API const char* RhiBackendApiToString(RhiBackendApi api) noexcept;
SPARKLE_RHI_API bool TryParseRhiBackendApi(std::string_view value, RhiBackendApi& outApi) noexcept;
SPARKLE_RHI_API RhiBackendApi ResolveBuildDefaultRhiBackendApi() noexcept;
