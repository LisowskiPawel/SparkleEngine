#pragma once

#include <DirectXMath.h>

struct PointLightDesc
{
	float luminousIntensity = 1.0f;
	float range = 0.0f;
	float radius = 0.05f;
	DirectX::XMFLOAT3 distanceAttenuationCoefficients = {0.0f, 0.0f, 1.0f};
	bool bCastShadow = true;
};
