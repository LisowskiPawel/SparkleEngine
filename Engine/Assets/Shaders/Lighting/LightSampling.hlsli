#pragma once

#include "/Engine/Common/Math.hlsli"
#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Random.hlsli"

namespace LightSampling
{
	static const uint LightTypeDirectional = 0u;
	static const uint LightTypePoint = 1u;
	static const uint LightTypeSpot = 2u;
	static const uint LightTypeRect = 3u;

	struct DirectLightSample
	{
		bool bValid;
		float3 DirectionWorld;
		float Distance;
		float3 IncidentRadiance;
		float PdfW;
		bool bIsDirectional;
		bool bCastsShadow;
	};

	DirectLightSample PunctualDirectLightSample(float3 surfaceToLight, float3 incidentRadiance, float distanceToLight, bool bIsDirectional, uint castShadow)
	{
		const bool bEmitting = any(incidentRadiance > 0.0f.xxx);
		const DirectLightSample sample = {bEmitting, SafeNormalize(surfaceToLight), distanceToLight, incidentRadiance, 1.0f, bIsDirectional, castShadow != 0u};
		return sample;
	}

	DirectLightSample AreaDirectLightSample(float3 positionWorld, float3 samplePositionWorld, float3 emitterNormalWorld, float3 emittedRadiance, float pdfA, uint castShadow)
	{
		const float3 surfaceToLight = samplePositionWorld - positionWorld;
		const float distanceToLight = length(surfaceToLight);
		const float3 directionWorld = surfaceToLight / max(distanceToLight, 1.0e-4f);
		const float cosLight = -dot(emitterNormalWorld, directionWorld);
		const float pdfW = pdfA * distanceToLight * distanceToLight / max(cosLight, 1.0e-4f);
		const bool bFacingSurface = cosLight > 1.0e-4f && pdfW > 1.0e-4f;
		const bool bEmitting = any(emittedRadiance > 0.0f.xxx);
		const DirectLightSample sample = {bFacingSurface && bEmitting, directionWorld, distanceToLight, emittedRadiance, pdfW, false, castShadow != 0u};
		return sample;
	}

	float3 PhotometricRgbToRadiometric(float3 color, float quantity)
	{
		const float luminance = CommonColor::LuminanceRec709(color);
		return luminance > 0.0f ? quantity * color / (683.0f * luminance) : 0.0f.xxx;
	}

	float2 StableLightSample2D(float3 positionWorld, uint lightIndex, uint dimensionTag, uint frameIndex)
	{
		uint state = CommonRandom::Hash(asuint(positionWorld.x));
		state = CommonRandom::Hash(state ^ asuint(positionWorld.y));
		state = CommonRandom::Hash(state ^ asuint(positionWorld.z));
		state = CommonRandom::Hash(state ^ (lightIndex * 1664525u + dimensionTag * 1013904223u + frameIndex));
		return CommonRandom::Random02(state);
	}
}
