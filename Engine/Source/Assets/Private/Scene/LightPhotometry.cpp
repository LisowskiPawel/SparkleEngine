// Converts the photometric units and colour temperature a light is authored with to the quantities light is computed from.

#include "Assets/Public/Scene/Lighting/LightPhotometry.h"

#include <algorithm>
#include <cmath>

// The conversions are Unreal's local light units: a luminous flux spreads evenly over the solid angle the light covers,
// and a luminance covers the area the light shows along its axis.
static float GetCandelaPerUnit(LocalLightUnit unit, float projectedSolidAngle, float projectedArea) noexcept
{
	switch (unit)
	{
		case LocalLightUnit::Lumen:
			return projectedSolidAngle > 0.0f ? 1.0f / projectedSolidAngle : 0.0f;
		case LocalLightUnit::Nit:
			return projectedArea;
		default:
			return 1.0f;
	}
}

float GetCandelaPerUnit(const PointLightDesc& light) noexcept
{
	return GetCandelaPerUnit(light.unit, 4.0f * DirectX::XM_PI, DirectX::XM_PI * light.sourceRadius * light.sourceRadius);
}

float GetCandelaPerUnit(const SpotLightDesc& light) noexcept
{
	// Lumens fill the whole outer cone evenly, so a lamp whose edge fades emits less than it states, as in Unreal.
	const float coneSolidAngle = DirectX::XM_2PI * (1.0f - std::cos(light.outerAngleRadians));
	return GetCandelaPerUnit(light.unit, coneSolidAngle, DirectX::XM_PI * light.sourceRadius * light.sourceRadius);
}

float GetCandelaPerUnit(const RectLightDesc& light) noexcept
{
	// The panel emits as a Lambertian surface, whose cosine-weighted hemisphere is pi.
	return GetCandelaPerUnit(light.unit, DirectX::XM_PI, light.width * light.height);
}

// Krystek 1985, "An algorithm to calculate correlated colour temperature": the Planckian locus in CIE 1960 (u, v).
static DirectX::XMFLOAT3 GetBlackbodyColor(float kelvin) noexcept
{
	const float t = std::clamp(kelvin, 1000.0f, 15000.0f);
	const float u = (0.860117757f + 1.54118254e-4f * t + 1.28641212e-7f * t * t) / (1.0f + 8.42420235e-4f * t + 7.08145163e-7f * t * t);
	const float v = (0.317398726f + 4.22806245e-5f * t + 4.20481691e-8f * t * t) / (1.0f - 2.89741816e-5f * t + 1.61456053e-7f * t * t);
	// (u, v) to XYZ of luminance one, then to linear Rec. 709.
	const float x = 1.5f * u / v;
	const float z = (4.0f - u - 10.0f * v) / (2.0f * v);
	const float red = 3.2404542f * x - 1.5371385f - 0.4985314f * z;
	const float green = -0.9692660f * x + 1.8760108f + 0.0415560f * z;
	const float blue = 0.0556434f * x - 0.2040259f + 1.0572252f * z;
	return {std::max(red, 0.0f), std::max(green, 0.0f), std::max(blue, 0.0f)};
}

DirectX::XMFLOAT3 GetEmittedColor(const SceneLightCommonDesc& light) noexcept
{
	if (light.temperatureKelvin <= 0.0f)
	{
		return light.color;
	}
	const DirectX::XMFLOAT3 blackbody = GetBlackbodyColor(light.temperatureKelvin);
	return {light.color.x * blackbody.x, light.color.y * blackbody.y, light.color.z * blackbody.z};
}
