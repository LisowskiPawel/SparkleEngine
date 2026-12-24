#pragma once

#include "/Engine/Lighting/DirectLightSampling.hlsli"

// Reservoir encoding of one light and the random point chosen on it.
namespace PackedLightSample
{
	float4 Pack(DirectLightSampling::LightId light, float2 shapeSample)
	{
		return float4(float(light.Type), float(light.Index), shapeSample);
	}

	// Light lists can shrink between frames, so a reused index may no longer exist.
	LightSampling::DirectLightSample Evaluate(float4 packedSample, float3 positionWorld)
	{
		const DirectLightSampling::LightId light = {uint(packedSample.x), uint(packedSample.y)};
		if (!DirectLightSampling::IsLightIdInRange(light))
		{
			return (LightSampling::DirectLightSample) 0;
		}
		return DirectLightSampling::SampleDirectLight(light, positionWorld, packedSample.zw);
	}
}
