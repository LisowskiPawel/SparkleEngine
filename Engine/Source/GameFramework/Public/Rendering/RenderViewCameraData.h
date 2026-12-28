// Describes the camera one view is rendered through.

#pragma once

#include <DirectXMath.h>

#include <cstdint>

enum class CameraProjectionKind : std::uint8_t
{
	Perspective,
	Orthographic,
};

struct RenderViewCameraData final
{
	DirectX::XMFLOAT3 WorldPosition{0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT3 WorldDirection{0.0f, 0.0f, 1.0f};
	float FovYDegrees = 60.0f;
	float NearZ = 0.1f;
	float FarZ = 1000.0f;
	float OrthographicHeightMeters = 10.0f;
	CameraProjectionKind ProjectionKind = CameraProjectionKind::Perspective;
};
