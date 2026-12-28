// Names an image the UI can draw, whether the UI made it or the renderer produced it.

#pragma once

#include <cstdint>

struct UiTextureHandle final
{
	// Zero names no image. The UI's own textures use the unique ids the UI library numbers them with, from one upwards.
	std::uint64_t Value = 0;

	constexpr explicit operator bool() const noexcept
	{
		const bool bValid = Value != 0;
		return bValid;
	}

	constexpr bool operator==(const UiTextureHandle&) const noexcept = default;
};

// The viewport's image, whichever texture holds it when the UI is drawn.
inline constexpr UiTextureHandle kViewportUiTexture{UINT64_MAX};
