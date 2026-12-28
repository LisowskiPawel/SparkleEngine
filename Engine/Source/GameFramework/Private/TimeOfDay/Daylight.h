// The light that the sun, the full moon and the sky give a level at a solar hour.

#pragma once

#include <DirectXMath.h>

struct Daylight final
{
	// The angle from +X toward +Z that the sun stands at. The full moon stands opposite to it.
	float SunAzimuthRadians;
	// Lux of the sky alone on level ground.
	float SkyIlluminance;

	// The sun or the moon, whichever is brighter: the way its light travels, the lux on a surface facing it, and its color.
	DirectX::XMFLOAT3 WorldLightDirection;
	float LightIlluminance;
	DirectX::XMFLOAT3 LightColor;
};

Daylight ComputeDaylight(float solarHour) noexcept;
