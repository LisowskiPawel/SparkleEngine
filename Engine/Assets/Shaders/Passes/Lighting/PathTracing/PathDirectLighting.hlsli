// Resample direct lights by their unshadowed contribution, then test visibility once (Talbot et al. 2005).

#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathSampling.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowTrace.hlsli"

namespace PathLighting
{
	bool SelectDirectLight(PathSurface surface, Seed seed, uint bounceIndex, out LightSampling::DirectLightSample chosenSample, out float3 chosenReflection)
	{
		chosenSample = (LightSampling::DirectLightSample) 0;
		chosenReflection = 0.0f.xxx;
		float weightSum = 0.0f;
		const uint candidateCount = DirectLightSampling::GetCandidateCount();
		const bool bPrimarySurface = bounceIndex == StartingSurface;

		[loop]
		for (uint candidateIndex = 0u; candidateIndex < candidateCount; ++candidateIndex)
		{
			const LightSamples random = GenerateLightSamples(seed, bounceIndex, candidateIndex);
			const DirectLightSampling::Candidate candidate = DirectLightSampling::SampleCandidate(candidateIndex, random.Candidate);
			const LightSampling::DirectLightSample sample = DirectLightSampling::SampleLight(candidate.Light, surface.WorldPosition, random.Shape);

			const SurfaceBsdf::Lobes lobes = SurfaceLighting::EvaluateDirectLightSample(surface, sample, 1.0f.xxx, bPrimarySurface);
			const float3 reflection = (lobes.Diffuse + lobes.Specular + lobes.Subsurface) * candidate.InverseProbability;

			const float weight = CommonColor::LuminanceRec709(reflection);
			weightSum += weight;
			const bool bSelectLight = random.Selection * weightSum < weight;
			if (bSelectLight)
			{
				chosenSample = sample;
				chosenReflection = reflection / weight;
			}
		}

		chosenReflection *= weightSum;
		const bool bDirectLight = weightSum > 0.0f;
		return bDirectLight;
	}

	float3 SampleDirectLighting(RaytracingAccelerationStructure sceneTlas, PathSurface surface, Seed seed, uint bounceIndex)
	{
		// A straight connection from inside a refractive solid misses the bend at the boundary.
		const bool bInsideGlass = surface.Material.bRefractive && surface.Material.RelativeIor > 1.0f;
		if (bInsideGlass)
		{
			return 0.0f.xxx;
		}

		LightSampling::DirectLightSample light;
		float3 reflection;
		const bool bSelected = SelectDirectLight(surface, seed, bounceIndex, light, reflection);
		const uint traceShadows = bounceIndex == StartingSurface ? DirectLightingEvaluateShadows : PathTraceShadows;
		if (!bSelected || traceShadows == 0u)
		{
			return reflection;
		}

		const float3 offset = surface.WorldTriangleNormal * surface.WorldPositionError;
		const float3 visibility = TraceDirectLightVisibility(sceneTlas, surface.WorldPosition, offset, light);
		return reflection * visibility;
	}
}
