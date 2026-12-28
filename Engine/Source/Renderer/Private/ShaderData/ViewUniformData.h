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
	// Textures keep the detail of the output resolution, which an upscaler recovers from a smaller render: log2(render / output),
	// as in NVIDIA's RTXPT and the upper limit of the DLSS Programming Guide, section 3.5.
	float TextureMipBias = 0.0f;
};

static_assert(offsetof(ViewUniformData, TextureMipBias) == 20u);
