#ifndef SPARKLE_LIGHT_SAMPLING_HLSLI
#define SPARKLE_LIGHT_SAMPLING_HLSLI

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
	};

	DirectLightSample PunctualDirectLightSample(float3 directionWorld, float3 incidentRadiance, float distanceToLight, bool bIsDirectional)
	{
		const bool bEmitting = any(incidentRadiance > 0.0f.xxx);
		const float3 radiance = max(incidentRadiance, 0.0f.xxx);
		const DirectLightSample sample = {bEmitting, SafeNormalize(directionWorld), distanceToLight, radiance, 1.0f, bIsDirectional};
		return sample;
	}

	DirectLightSample AreaDirectLightSample(float3 positionWorld, float3 samplePositionWorld, float3 emitterNormalWorld, float3 emittedRadiance, float pdfA, float rangeCutoff)
	{
		const float3 surfaceToLight = samplePositionWorld - positionWorld;
		const float distanceToLight = length(surfaceToLight);
		if (distanceToLight <= 1.0e-4f || pdfA <= 0.0f || rangeCutoff <= 0.0f)
		{
			return (DirectLightSample) 0;
		}

		const float3 directionWorld = surfaceToLight / distanceToLight;
		const float3 normalWorld = SafeNormalize(emitterNormalWorld);
		const float cosLight = dot(normalWorld, -directionWorld);
		if (cosLight <= 1.0e-4f)
		{
			return (DirectLightSample) 0;
		}

		const float pdfW = pdfA * distanceToLight * distanceToLight / cosLight;
		if (pdfW <= 1.0e-4f)
		{
			return (DirectLightSample) 0;
		}

		const bool bEmitting = any(emittedRadiance > 0.0f.xxx);
		const float3 radiance = max(emittedRadiance, 0.0f.xxx) * rangeCutoff;
		const DirectLightSample sample = {bEmitting, directionWorld, distanceToLight, radiance, pdfW, false};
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

#endif
