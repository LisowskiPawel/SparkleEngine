#ifndef SPARKLE_DIRECT_LIGHT_SAMPLING_HLSLI
#define SPARKLE_DIRECT_LIGHT_SAMPLING_HLSLI

#include "/Engine/Resources/LightGpuData.hlsli"
#include "/Engine/Resources/SceneLightingUniformData.hlsli"

#include "/Engine/Lighting/AreaLights.hlsli"

namespace DirectLightSampling
{
	struct LightId
	{
		uint Type;
		uint Index;
	};

	uint GetLightCount(uint type)
	{
		switch (type)
		{
			case LightSampling::LightTypeDirectional:
				return SceneLighting.DirectionalLightCount;
			case LightSampling::LightTypePoint:
				return SceneLighting.PointLightCount;
			case LightSampling::LightTypeSpot:
				return SceneLighting.SpotLightCount;
			case LightSampling::LightTypeRect:
				return SceneLighting.RectLightCount;
			default:
				return 0u;
		}
	}

	bool IsLightIdInRange(LightId light)
	{
		return light.Index < GetLightCount(light.Type);
	}

	uint GetDirectLightCount()
	{
		return SceneLighting.DirectionalLightCount + SceneLighting.PointLightCount + SceneLighting.SpotLightCount + SceneLighting.RectLightCount;
	}

	// The proposal is indexed by the light counts from this dispatch.
	LightId SampleUniformLight(uint lightCount, float random)
	{
		uint index = min(uint(saturate(random) * float(lightCount)), lightCount - 1u);
		[unroll]
		for (uint type = LightSampling::LightTypeDirectional; type < LightSampling::LightTypeRect; ++type)
		{
			const uint count = GetLightCount(type);
			if (index < count)
			{
				const LightId light = {type, index};
				return light;
			}
			index -= count;
		}
		const LightId light = {LightSampling::LightTypeRect, index};
		return light;
	}

	bool CastsShadow(LightId light)
	{
		switch (light.Type)
		{
			case LightSampling::LightTypeDirectional:
				return DirectionalLights[light.Index].CastShadow != 0u;
			case LightSampling::LightTypePoint:
				return PointLights[light.Index].CastShadow != 0u;
			case LightSampling::LightTypeSpot:
				return SpotLights[light.Index].CastShadow != 0u;
			case LightSampling::LightTypeRect:
				return RectLights[light.Index].CastShadow != 0u;
			default:
				return false;
		}
	}

	LightSampling::DirectLightSample SampleDirectLight(LightId light, float3 positionWorld, float2 shapeSample)
	{
		switch (light.Type)
		{
			case LightSampling::LightTypeDirectional:
				return AreaLights::SampleDirectionalLight(light.Index, shapeSample);
			case LightSampling::LightTypePoint:
				return AreaLights::SamplePointLight(positionWorld, light.Index, shapeSample);
			case LightSampling::LightTypeSpot:
				return AreaLights::SampleSpotLight(positionWorld, light.Index, shapeSample);
			case LightSampling::LightTypeRect:
				return AreaLights::SampleRectLight(positionWorld, light.Index, shapeSample);
			default:
				return (LightSampling::DirectLightSample) 0;
		}
	}
}

#endif
