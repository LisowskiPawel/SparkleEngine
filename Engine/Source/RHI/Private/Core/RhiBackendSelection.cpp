#include "RHI/Public/Core/RhiBackendSelection.h"

#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Core/RhiBackendApi.h"

#include <string_view>

const char* RhiBackendApiToString(ERhiBackendApi api) noexcept
{
	switch (api)
	{
		case ERhiBackendApi::D3D12:
			return "D3D12";
		case ERhiBackendApi::Vulkan:
			return "Vulkan";
		case ERhiBackendApi::Unknown:
		default:
			return "Unknown";
	}
}

bool TryParseRhiBackendApi(std::string_view value, ERhiBackendApi& outApi) noexcept
{
	const bool bShortD3D12Alias = Strings::EqualsIgnoreCase(value, "d3d12") || Strings::EqualsIgnoreCase(value, "dx12");
	const bool bIsD3D12Alias = bShortD3D12Alias || (Strings::EqualsIgnoreCase(value, "direct3d12"));

	if (bIsD3D12Alias)
	{
		outApi = ERhiBackendApi::D3D12;
		return true;
	}

	if (Strings::EqualsIgnoreCase(value, "vulkan") || Strings::EqualsIgnoreCase(value, "vk"))
	{
		outApi = ERhiBackendApi::Vulkan;
		return true;
	}

	return false;
}

ERhiBackendApi ResolveBuildDefaultRhiBackendApi() noexcept
{
	#if defined(SPARKLE_RHI_DEFAULT_BACKEND_VULKAN)
	return ERhiBackendApi::Vulkan;
	#else
	return ERhiBackendApi::D3D12;
	#endif
}
