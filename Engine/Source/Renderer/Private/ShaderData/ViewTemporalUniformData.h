// The view's previous-frame state as the temporal shaders read it.

#pragma once

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>

struct alignas(256) ViewTemporalUniformData
{
	DirectX::XMFLOAT4X4 PreviousWorldToViewMatrix = {};
	DirectX::XMFLOAT4X4 PreviousViewToClipMatrix = {};
	DirectX::XMFLOAT4X4 PreviousWorldToClipMatrix = {};
	DirectX::XMFLOAT2 CurrentNdcJitter = {0.0f, 0.0f};
	DirectX::XMFLOAT2 PreviousNdcJitter = {0.0f, 0.0f};
	std::uint32_t HistoryValid = 0u;
};

static_assert(sizeof(ViewTemporalUniformData) == 256u);
static_assert(offsetof(ViewTemporalUniformData, HistoryValid) == 208u);
