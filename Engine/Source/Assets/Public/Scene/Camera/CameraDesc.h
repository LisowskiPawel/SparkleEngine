// Describes one camera: its name, pose and perspective projection.

#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <string>

enum class CameraProjectionKind : std::uint8_t
{
	Perspective = 0,
	Orthographic,
	Unknown
};

struct CameraDesc
{
	std::string name;
	DirectX::XMFLOAT3 position{0.0f, 0.0f, -4.0f};
	float yawRadians = 0.0f;
	float pitchRadians = 0.0f;
	float fovYDegrees = 60.0f;
	float nearZ = 0.1f;
	float farZ = 1000.0f;
};
