// Describes one camera: where it looks from and how it projects.

#pragma once

#include <DirectXMath.h>

#include <string>

struct CameraDesc
{
	std::string Name;
	DirectX::XMFLOAT3 Position{0.0f, 0.0f, -4.0f};
	float YawRadians = 0.0f;
	float PitchRadians = 0.0f;
	float FovYDegrees = 60.0f;
	float NearZ = 0.1f;
	float FarZ = 1000.0f;
};
