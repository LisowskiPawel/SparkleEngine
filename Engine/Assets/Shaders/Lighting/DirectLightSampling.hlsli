// Offers the lights of the scene for resampling, samples them, and encodes a choice so a reservoir can store it.

#pragma once

#include "/Engine/Lighting/AnalyticLights.hlsli"
#include "/Engine/Lighting/EmissiveTriangleLights.hlsli"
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
		const uint counts[5] = {SceneLighting.DirectionalLightCount, SceneLighting.PointLightCount, SceneLighting.SpotLightCount, SceneLighting.RectLightCount, SceneLighting.EmissiveTriangleCount};
		return type <= LightSampling::LightTypeEmissiveTriangle ? counts[type] : 0u;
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
		return SceneLighting.PointLightCount + SceneLighting.SpotLightCount + SceneLighting.RectLightCount;
	}

	// Directional and local lights come first, then the emissive triangles.
	uint GetAnalyticCandidateCount()
	{
		return SceneLighting.DirectionalLightCount + min(GetLocalLightCount(), MaximumLocalCandidateCount);
	}

	uint GetCandidateCount(uint triangleCandidateCount)
	{
		return GetAnalyticCandidateCount() + (SceneLighting.EmissiveTriangleCount > 0u ? triangleCandidateCount : 0u);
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

	// Each candidate draws from its own equal share of the total power.
	Candidate SampleEmissiveTriangle(uint stratum, uint triangleCandidateCount, float random)
	{
		const float candidateCount = float(triangleCandidateCount);
		const uint triangleIndex = EmissiveTriangleLights::SelectTriangle((float(stratum) + random) / candidateCount);
		const float expectedCount = candidateCount * EmissiveTriangleLights::SelectionProbability(triangleIndex);
		const Candidate candidate = {{LightSampling::LightTypeEmissiveTriangle, triangleIndex}, expectedCount > 0.0f ? rcp(expectedCount) : 0.0f};
		return candidate;
	}

	// Directional lights reach every surface, so each is always offered. The analytic local lights are split into equal
	// strata that offer one light each. Keeping the kinds apart follows RTXDI, which samples infinite and local lights
	// separately.
	Candidate SampleCandidate(uint candidateIndex, uint triangleCandidateCount, float random)
	{
		if (candidateIndex < SceneLighting.DirectionalLightCount)
		{
			const Candidate directional = {{LightSampling::LightTypeDirectional, candidateIndex}, 1.0f};
			return directional;
		}

		const uint analyticCandidateCount = GetAnalyticCandidateCount();
		if (candidateIndex >= analyticCandidateCount)
		{
			return SampleEmissiveTriangle(candidateIndex - analyticCandidateCount, triangleCandidateCount, random);
		}

		const uint localLightCount = GetLocalLightCount();
		const float stratumSize = float(localLightCount) / float(min(localLightCount, MaximumLocalCandidateCount));
		const float position = (float(candidateIndex - SceneLighting.DirectionalLightCount) + random) * stratumSize;
		const uint localIndex = min(uint(position), localLightCount - 1u);
		const Candidate local = {GetLocalLight(localIndex), stratumSize};
		return local;
	}

	LightSampling::DirectLightSample SampleLight(LightId light, float3 positionWorld, float2 shapeSample)
	{
		switch (light.Type)
		{
			case LightSampling::LightTypeDirectional:
				return AnalyticLights::SampleDirectionalLight(light.Index, shapeSample);
			case LightSampling::LightTypePoint:
				return AnalyticLights::SamplePointLight(positionWorld, light.Index, shapeSample);
			case LightSampling::LightTypeSpot:
				return AnalyticLights::SampleSpotLight(positionWorld, light.Index, shapeSample);
			case LightSampling::LightTypeRect:
				return AnalyticLights::SampleRectLight(positionWorld, light.Index, shapeSample);
			case LightSampling::LightTypeEmissiveTriangle:
				return EmissiveTriangleLights::SamplePoint(positionWorld, light.Index, shapeSample);
			default:
				return (LightSampling::DirectLightSample) 0;
		}
	}

	// The sample as one of the candidates of a surface: together they compete with the ray it scatters.
	LightSampling::DirectLightSample SampleDirectLight(LightId light, uint triangleCandidateCount, float3 positionWorld, float2 shapeSample)
	{
		LightSampling::DirectLightSample sample = SampleLight(light, positionWorld, shapeSample);
		sample.CompetingPdfW *= float(triangleCandidateCount);
		return sample;
	}

	// A reservoir stores the light and the random point on it, so any surface can re-evaluate the same sample.
	float4 PackSample(LightId light, float2 shapeSample)
	{
		return float4(float(light.Type), float(light.Index), shapeSample);
	}

	// The light as it is now, or as it was in the last frame, like RTXDI's RAB_LoadLightInfo. Each table keeps the rows of the
	// last frame behind those of this one. Light lists can shrink between frames, so a reused index may no longer exist.
	LightSampling::DirectLightSample EvaluatePackedSample(float4 packedSample, float3 positionWorld, bool bPreviousFrame)
	{
		LightId light = {uint(packedSample.x), uint(packedSample.y)};
		const uint lightCount = GetLightCount(light.Type);
		if (light.Index >= lightCount)
		{
			return (LightSampling::DirectLightSample) 0;
		}
		if (bPreviousFrame)
		{
			const bool bTriangle = light.Type == LightSampling::LightTypeEmissiveTriangle;
			light.Index = bTriangle ? EmissiveTriangleLights::GetPreviousTriangleIndex(light.Index) : light.Index + lightCount;
		}
		return SampleDirectLight(light, EmissiveTriangleLights::PrimaryCandidateCount, positionWorld, packedSample.zw);
	}
}
