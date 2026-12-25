// A texture as the GPU holds it.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/Resources/TextureTypes.h"

#include <cstdint>

struct GpuTexture final
{
	RhiOwnedResourceHandle Resource = {};
	RhiResourceViewHandle ShaderResourceView = {};
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t ArraySize = 0;
	RhiTextureDimension Dimension = RhiTextureDimension::Texture2D;
	PixelFormat Format = PixelFormat::Unknown;
	std::uint16_t MipCount = 0;
	std::uint64_t EstimatedByteSize = 0;

	constexpr explicit operator bool() const noexcept { return Resource && ShaderResourceView; }
};
