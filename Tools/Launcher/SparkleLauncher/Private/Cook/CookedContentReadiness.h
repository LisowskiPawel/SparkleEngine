#pragma once

#include <cstdint>
#include <filesystem>
#include <string_view>

namespace SparkleLauncher
{
	enum class CookedShaderPublicationState : std::uint8_t
	{
		Missing,
		Invalid,
		Ready
	};

	struct CookedContentReadiness
	{
		bool bTexturesReady = false;
		CookedShaderPublicationState Shaders = CookedShaderPublicationState::Missing;

		bool IsReady() const noexcept;
	};

	CookedContentReadiness InspectCookedContentReadiness(const std::filesystem::path& cooked, std::string_view graphicsApi);
}
