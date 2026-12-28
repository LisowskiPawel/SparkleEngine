// The scene's lights as the lighting shaders read them.

#pragma once

#include <DirectXMath.h>

#include <cstdint>

struct DirectionalLightGpuData
{
	DirectX::XMFLOAT3 WorldDirection = {0.0f, -1.0f, 0.0f};
	// Illuminance in lux.
	float Illuminance = 1.0f;

	DirectX::XMFLOAT3 Color = {1.0f, 1.0f, 1.0f};

	float AngularSizeRadians = 0.009308f;

	std::uint32_t CastShadow = 1u;
	DirectX::XMUINT3 Padding = {0u, 0u, 0u};
};

struct PointLightGpuData
{
	DirectX::XMFLOAT3 WorldPosition = {0.0f, 0.0f, 0.0f};
	float Range = 0.0f;

	DirectX::XMFLOAT3 Color = {1.0f, 1.0f, 1.0f};
	// Luminous intensity in candela.
	float LuminousIntensity = 1.0f;

	float Radius = 0.05f;
	std::uint32_t CastShadow = 1u;
	DirectX::XMUINT2 Padding = {0u, 0u};
};

struct SpotLightGpuData
{
	DirectX::XMFLOAT3 WorldPosition = {0.0f, 0.0f, 0.0f};
	float Range = 0.0f;

	DirectX::XMFLOAT3 WorldDirection = {0.0f, -1.0f, 0.0f};
	float InnerAngleCosine = 1.0f;

	DirectX::XMFLOAT3 Color = {1.0f, 1.0f, 1.0f};
	// Luminous intensity in candela.
	float LuminousIntensity = 1.0f;

	float Radius = 0.05f;
	float OuterAngleCosine = 0.0f;
	std::uint32_t CastShadow = 1u;
	std::uint32_t Padding = 0u;
};

struct RectLightGpuData
{
	DirectX::XMFLOAT3 WorldPosition = {0.0f, 0.0f, 0.0f};
	float Width = 1.0f;

	DirectX::XMFLOAT3 WorldDirection = {0.0f, -1.0f, 0.0f};
	float Height = 1.0f;

	DirectX::XMFLOAT3 WorldTangent = {1.0f, 0.0f, 0.0f};
	// Luminance in candela per square meter.
	float Luminance = 1.0f;

	DirectX::XMFLOAT3 Color = {1.0f, 1.0f, 1.0f};
	std::uint32_t CastShadow = 1u;
};

// A row is uploaded again only when its bytes change, so its padding has to be initialized.
static_assert(sizeof(DirectionalLightGpuData) == 48, "Directional light GPU data must be 48 bytes");
static_assert(sizeof(PointLightGpuData) == 48, "Point light GPU data must be 48 bytes");
static_assert(sizeof(SpotLightGpuData) == 64, "Spot light GPU data must be 64 bytes");
static_assert(sizeof(RectLightGpuData) == 64, "Rect light GPU data must be 64 bytes");
