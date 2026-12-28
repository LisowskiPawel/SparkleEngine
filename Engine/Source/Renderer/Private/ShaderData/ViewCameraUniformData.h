// The view's camera as the shaders read it.

#pragma once

#include <DirectXMath.h>

#include <cstddef>

struct alignas(256) ViewCameraUniformData
{
	DirectX::XMFLOAT4X4 ViewMTX = {};
	DirectX::XMFLOAT4X4 ProjectionMTX = {};
	DirectX::XMFLOAT4X4 ViewProjMTX = {};
	DirectX::XMFLOAT4X4 InvViewMTX = {};
	float NearZ = 0.0f;
	float FarZ = 0.0f;
};

static_assert(sizeof(ViewCameraUniformData) == 512u, "View camera uniform data must fit two aligned CBV slots");
static_assert(offsetof(ViewCameraUniformData, FarZ) == 260u);
