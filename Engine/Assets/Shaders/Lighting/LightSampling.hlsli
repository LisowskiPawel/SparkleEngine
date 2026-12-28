// One sampled point of a light as a surface receives it: direction, distance, radiance and sampling density.

#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"

namespace LightSampling
{
	static const uint LightTypeDirectional = 0u;
	static const uint LightTypePoint = 1u;
	static const uint LightTypeSpot = 2u;
	static const uint LightTypeRect = 3u;

	struct DirectLightSample
	{
		bool bValid;
		float3 WorldDirection;
		float Distance;
		// Radiance for an area sample; irradiance on a surface facing the light for a punctual one, whose PdfW is one.
		float3 IncidentRadiance;
		float PdfW;
		bool bIsDirectional;
		bool bCastsShadow;
	};

	DirectLightSample PunctualDirectLightSample(float3 surfaceToLight, float3 irradiance, float distanceToLight, bool bIsDirectional, uint castShadow)
	{
		const bool bEmitting = any(irradiance > 0.0f.xxx);
		const DirectLightSample sample = {bEmitting, SafeNormalize(surfaceToLight), distanceToLight, irradiance, 1.0f, bIsDirectional, castShadow != 0u};
		return sample;
	}

	// Converts the area density of a point on a one-sided emitter to solid angle at the surface, dw = dA cos / d^2
	// (PBRT-v4 4.2.3). The floor on that density drops points closer than about a centimetre times the square root
	// of the emitter area, where the estimate would be unbounded: a declared bias.
	DirectLightSample AreaDirectLightSample(float3 worldPosition, float3 worldSamplePosition, float3 worldEmitterNormal, float3 emittedRadiance, float pdfA, uint castShadow)
	{
		const float3 surfaceToLight = worldSamplePosition - worldPosition;
		const float distanceToLight = length(surfaceToLight);
		const float3 worldDirection = surfaceToLight / max(distanceToLight, 1.0e-4f);

		const float cosLight = -dot(worldEmitterNormal, worldDirection);
		const float pdfW = pdfA * distanceToLight * distanceToLight / max(cosLight, 1.0e-4f);
		const bool bFacingSurface = cosLight > 1.0e-4f && pdfW > 1.0e-4f;
		const bool bEmitting = any(emittedRadiance > 0.0f.xxx);
		const DirectLightSample sample = {bFacingSurface && bEmitting, worldDirection, distanceToLight, emittedRadiance, pdfW, false, castShadow != 0u};
		return sample;
	}

	// The colour is scaled so that its Rec. 709 luminance carries the whole photometric quantity.
	float3 PhotometricRgbToRadiometric(float3 color, float quantity)
	{
		const float luminance = CommonColor::LuminanceRec709(color);
		const float3 photometricRgbToRadiometric = luminance > 0.0f ? quantity * color / (LUMINOUS_EFFICACY * luminance) : 0.0f.xxx;
		return photometricRgbToRadiometric;
	}
}
