#include "Capture/RhiCaptureFormat.h"

#include <algorithm>

bool IsRhiCaptureFormatSupported(PixelFormat format) noexcept
{
	constexpr PixelFormat readable[]{
		PixelFormat::R32G32B32A32_Float,
		PixelFormat::R32_Float,
		PixelFormat::R16G16B16A16_Float,
		PixelFormat::R8G8B8A8_UNorm,
		PixelFormat::R8G8B8A8_UNorm_Srgb,
		PixelFormat::B8G8R8A8_UNorm,
		PixelFormat::B8G8R8A8_UNorm_Srgb
	};
	return std::ranges::find(readable, format) != std::end(readable);
}
