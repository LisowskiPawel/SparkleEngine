// The view's output and display mode as the shaders read them.

#pragma once

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>

struct alignas(256) ViewUniformData
{
	DirectX::XMFLOAT2 ViewportSize = {1.0f, 1.0f};
	DirectX::XMFLOAT2 ViewportSizeInv = {1.0f, 1.0f};
	std::uint32_t RenderViewModeIndex = 0u;

	// Mip levels relative to the rasterized footprint. Spatial upscaling uses the original footprint.
	float TextureMipBias = 0.0f;
};

static_assert(offsetof(ViewUniformData, TextureMipBias) == 20u);
