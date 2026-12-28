// Looks up the radiance the sky sends from a world direction.

#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Resources/SkyUniformData.hlsli"

// Equirectangular map with +Y up: longitude runs along U, the polar angle along V.
float2 ComputeSkyUv(float3 direction, float rotationRadians)
{
	const float u = (atan2(direction.z, direction.x) - rotationRadians) * INV_TWO_PI;
	const float v = acos(clamp(direction.y, -1.0f, 1.0f)) * INV_PI;
	return float2(frac(u), v);
}

float3 SampleSkyRadiance(Texture2D skyTexture, Texture2D secondSkyTexture, SamplerState skySampler, float3 directionWorld)
{
	if (SkyEnabled == 0u)
	{
		return 0.0f.xxx;
	}

	const float2 uv = ComputeSkyUv(directionWorld, SkyRotationRadians);
	const float2 secondUv = ComputeSkyUv(directionWorld, SecondSkyRotationRadians);
	const float3 luminance = skyTexture.SampleLevel(skySampler, uv, 0.0f).rgb * SkyLuminance;
	const float3 secondLuminance = secondSkyTexture.SampleLevel(skySampler, secondUv, 0.0f).rgb * SecondSkyLuminance;
	return (luminance + secondLuminance) * SkyColor / LUMINOUS_EFFICACY;
}
