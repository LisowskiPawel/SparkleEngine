#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Device/RhiFrameConstants.h"

#include <cstdint>

namespace RhiPresentationDefaults
{
	// The presentation image stores sRGB-encoded SDR values in UNorm channels.
	inline constexpr PixelFormat SdrColorFormat = PixelFormat::R8G8B8A8_UNorm;
	inline constexpr std::uint32_t DefaultBackBufferCount = 3u;
	inline constexpr std::uint32_t MinBackBufferCount = 2u;
	inline constexpr std::uint32_t MaxBackBufferCount = 3u;
	inline constexpr std::uint32_t DefaultMaximumFramesInFlight = 2u;
	inline constexpr std::uint32_t MinFramesInFlight = 1u;
	inline constexpr std::uint32_t MaxFramesInFlight = RhiFrameConstants::MaxFrameSlotCount;
}

struct RhiPresentationConfiguration final
{
	std::uint32_t BackBufferCount = RhiPresentationDefaults::DefaultBackBufferCount;
	std::uint32_t MaximumFramesInFlight = RhiPresentationDefaults::DefaultMaximumFramesInFlight;
};
