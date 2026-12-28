// Looks up the radiance the sky sends from a world-space direction.

#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Resources/SkyUniformData.hlsli"

// Equirectangular map with +Y up: longitude runs along U, the polar angle along V.
float2 ComputeSkyUv(float3 worldDirection, float rotationRadians)
{
	const float u = (atan2(worldDirection.z, worldDirection.x) - rotationRadians) * INV_TWO_PI;
	const float vertical = clamp(worldDirection.y, -1.0f, 1.0f);
	const float v = acos(vertical) * INV_PI;
	const float wrappedU = frac(u);
	const float2 skyUv = float2(wrappedU, v);
	return skyUv;
}

float3 SampleSkyRadiance(Texture2D skyTexture, Texture2D secondSkyTexture, SamplerState skySampler, float3 worldDirection)
{
	const bool bSkyDisabled = SkyEnabled == 0u;
	if (bSkyDisabled)
	{
		return 0.0f.xxx;
	}

	const float2 uv = ComputeSkyUv(worldDirection, SkyRotationRadians);
	const float2 secondUv = ComputeSkyUv(worldDirection, SecondSkyRotationRadians);
	const float3 luminance = skyTexture.SampleLevel(skySampler, uv, 0.0f).rgb * SkyLuminance;
	const float3 secondLuminance = secondSkyTexture.SampleLevel(skySampler, secondUv, 0.0f).rgb * SecondSkyLuminance;
	const float3 skyRadiance = (luminance + secondLuminance) * SkyColor / LUMINOUS_EFFICACY;
	return skyRadiance;
}
