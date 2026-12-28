// The sky's color and the luminance and rotation of its two images as the shaders read them.

#pragma once

#include <DirectXMath.h>

#include <cstdint>

struct RenderSky;

struct SkyUniformData
{
	DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
	std::uint32_t Enabled = 1u;
	float Luminance = 1.0f;
	float RotationRadians = 0.0f;
	float SecondLuminance = 0.0f;
	float SecondRotationRadians = 0.0f;
};

static_assert(sizeof(SkyUniformData) == 32);

SkyUniformData MakeSkyUniformData(const RenderSky& sky) noexcept;
