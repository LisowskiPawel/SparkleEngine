// The scene retained for one frame in flight.

#pragma once

#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "Scene/Frame/RenderGeometry.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"

#include <DirectXMath.h>

struct GpuTexture;

struct RenderSkyImage final
{
	const GpuTexture* Texture = nullptr;
	float Luminance = 1.0f;
	float RotationRadians = 0.0f;
};

struct RenderSky final
{
	RenderSkyImage Image;
	RenderSkyImage SecondImage;
	DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
	float RotationRadians = 0.0f;
	float PreviousRotationRadians = 0.0f;
	bool bEnabled = true;
};

struct RenderSceneFrame final
{
	RenderGeometry Geometry;
	RenderSky Sky;
	GpuSceneBuffers GpuBuffers;
	RhiOwnedResourceHandle Tlas = {};
};
