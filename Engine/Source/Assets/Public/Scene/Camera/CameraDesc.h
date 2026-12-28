// Describes one camera: where it looks from and how it projects.

#pragma once

#include <DirectXMath.h>

#include <string>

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
