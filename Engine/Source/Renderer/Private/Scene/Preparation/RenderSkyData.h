#pragma once

#include <DirectXMath.h>

struct GpuTexture;

struct RenderSkyData final
{
	const GpuTexture* texture = nullptr;
	DirectX::XMFLOAT3 color{1.0f, 1.0f, 1.0f};
	float brightness = 1.0f;
	bool bEnabled = true;

	bool HasTexture() const noexcept { return texture != nullptr; }
};
