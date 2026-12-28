// Names the graphics APIs that the engine can run on.

#include "RHI/Public/Core/RhiBackendApi.h"

#include "Core/Public/Strings/StringUtils.h"

#include <string_view>

const char* RhiBackendApiToString(RhiBackendApi api) noexcept
{
	switch (api)
	{
		case RhiBackendApi::D3D12:
			return "D3D12";
		case RhiBackendApi::Vulkan:
			return "Vulkan";
		case RhiBackendApi::Unknown:
		default:
			return "Unknown";
	}
}

bool TryParseRhiBackendApi(std::string_view value, RhiBackendApi& outApi) noexcept
{
	const bool bShortD3D12Alias = Strings::EqualsIgnoreCase(value, "d3d12") || Strings::EqualsIgnoreCase(value, "dx12");
	const bool bIsD3D12Alias = bShortD3D12Alias || Strings::EqualsIgnoreCase(value, "direct3d12");

	if (bIsD3D12Alias)
	{
		outApi = RhiBackendApi::D3D12;
		return true;
	}

	const bool bVulkanRequested = Strings::EqualsIgnoreCase(value, "vulkan") || Strings::EqualsIgnoreCase(value, "vk");
	if (bVulkanRequested)
	{
		outApi = RhiBackendApi::Vulkan;
		return true;
	}

	return false;
}

RhiBackendApi ResolveBuildDefaultRhiBackendApi() noexcept
{
#if defined(SPARKLE_RHI_DEFAULT_BACKEND_VULKAN)
	return RhiBackendApi::Vulkan;
#else
	return RhiBackendApi::D3D12;
#endif
}
