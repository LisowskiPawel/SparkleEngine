// Offers the lights of the scene for resampling, samples them, and encodes a choice so a reservoir can store it.

#pragma once

#include "/Engine/Lighting/AnalyticLights.hlsli"
#include "/Engine/Resources/SceneLightingUniformData.hlsli"

namespace DirectLightSampling
{
	struct LightId
	{
		uint Type;
		uint Index;
	};

	// The counts are listed in the order of the LightSampling light types.
	uint GetLightCount(uint type)
	{
		const uint counts[4] = {SceneLighting.DirectionalLightCount, SceneLighting.PointLightCount, SceneLighting.SpotLightCount, SceneLighting.RectLightCount};
		const uint lightCount = type <= LightSampling::LightTypeRect ? counts[type] : 0u;
		return lightCount;
	}

	// A light offered to resampling, with the inverse of the probability it had of being offered.
	struct Candidate
	{
		LightId Light;
		float InverseProbability;
	};

	// RTXDI's default, RTXDI_DIInitialSamplingParameters::numLocalLightSamples.
	static const uint MaximumLocalCandidateCount = 8u;

	uint GetLocalLightCount()
	{
		const uint localLightCount = SceneLighting.PointLightCount + SceneLighting.SpotLightCount + SceneLighting.RectLightCount;
		return localLightCount;
	}

	uint GetCandidateCount()
	{
		const uint localLightCount = GetLocalLightCount();
		const uint candidateCount = SceneLighting.DirectionalLightCount + min(localLightCount, MaximumLocalCandidateCount);
		return candidateCount;
	}

	LightId GetLocalLight(uint index)
	{
		uint type = LightSampling::LightTypePoint;
		for (; type < LightSampling::LightTypeRect && index >= GetLightCount(type); ++type)
		{
			index -= GetLightCount(type);
		}

		const LightId light = {type, index};
		return light;
	}

	// Directional lights reach every surface, so each is always offered. The analytic local lights are split into equal
	// strata that offer one light each. Keeping the kinds apart follows RTXDI, which samples infinite and local lights
	// separately.
	Candidate SampleCandidate(uint candidateIndex, float random)
	{
		const bool bDirectionalLight = candidateIndex < SceneLighting.DirectionalLightCount;
		if (bDirectionalLight)
		{
			const Candidate directional = {{LightSampling::LightTypeDirectional, candidateIndex}, 1.0f};
			return directional;
		}

		const uint localLightCount = GetLocalLightCount();
		const uint candidateCount = min(localLightCount, MaximumLocalCandidateCount);
		const float stratumSize = float(localLightCount) / float(candidateCount);
		const float position = (float(candidateIndex - SceneLighting.DirectionalLightCount) + random) * stratumSize;
		const uint localIndex = min(uint(position), localLightCount - 1u);
		const Candidate local = {GetLocalLight(localIndex), stratumSize};
		return local;
	}

	LightSampling::DirectLightSample SampleLight(LightId light, float3 worldPosition, float2 shapeSample)
	{
		switch (light.Type)
		{
			case LightSampling::LightTypeDirectional:
			{
				const LightSampling::DirectLightSample computedResolvedLight = AnalyticLights::SampleDirectionalLight(light.Index, shapeSample);
				return computedResolvedLight;
			}

			case LightSampling::LightTypePoint:
			{
				const LightSampling::DirectLightSample computedResolvedLight = AnalyticLights::SamplePointLight(worldPosition, light.Index, shapeSample);
				return computedResolvedLight;
			}

			case LightSampling::LightTypeSpot:
			{
				const LightSampling::DirectLightSample computedResolvedLight = AnalyticLights::SampleSpotLight(worldPosition, light.Index, shapeSample);
				return computedResolvedLight;
			}

			case LightSampling::LightTypeRect:
			{
				const LightSampling::DirectLightSample computedResolvedLight = AnalyticLights::SampleRectLight(worldPosition, light.Index, shapeSample);
				return computedResolvedLight;
			}

			default:
			{
				const LightSampling::DirectLightSample resolvedLight = (LightSampling::DirectLightSample) 0;
				return resolvedLight;
			}
		}
	}

	// A reservoir stores the light and the random point on it, so any surface can re-evaluate the same sample.
	float4 PackSample(LightId light, float2 shapeSample)
	{
		const float4 result = float4(float(light.Type), float(light.Index), shapeSample);
		return result;
	}

	// The light as it is now, or as it was in the last frame, like RTXDI's RAB_LoadLightInfo. Each table keeps the rows of the
	// last frame behind those of this one. Light lists can shrink between frames, so a reused index may no longer exist.
	LightSampling::DirectLightSample EvaluatePackedSample(float4 packedSample, float3 worldPosition, bool bPreviousFrame)
	{
		LightId light = {uint(packedSample.x), uint(packedSample.y)};
		const uint lightCount = GetLightCount(light.Type);
		const bool bInvalidLightIndex = light.Index >= lightCount;
		if (bInvalidLightIndex)
		{
			const LightSampling::DirectLightSample resolvedPackedSample = (LightSampling::DirectLightSample) 0;
			return resolvedPackedSample;
		}

		if (bPreviousFrame)
		{
			light.Index += lightCount;
		}

		const LightSampling::DirectLightSample computedResolvedPackedSample = SampleLight(light, worldPosition, packedSample.zw);
		return computedResolvedPackedSample;
	}
}
