#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Resources/SkyUniformData.hlsli"

float2 ComputeSkyUv(float3 direction)
{
	const float u = atan2(direction.z, direction.x) * INV_TWO_PI;
	const float v = acos(clamp(direction.y, -1.0f, 1.0f)) * INV_PI;
	return float2(frac(u), v);
}

float3 SampleSkyRadiance(Texture2D skyTexture, SamplerState skySampler, float3 directionWorld)
{
	if (SkyEnabled == 0u)
	{
		return 0.0f.xxx;
	}

	const float2 uv = ComputeSkyUv(directionWorld);
	return skyTexture.SampleLevel(skySampler, uv, 0.0f).rgb * SkyColor * SkyBrightness;
}
