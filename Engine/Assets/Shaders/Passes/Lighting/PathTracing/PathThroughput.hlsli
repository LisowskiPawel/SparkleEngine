// The primary lobe owns its share of every later bounce, including light that arrives from the sky.

#pragma once

#include "/Engine/RayTracing/SolidTransport.hlsli"
#include "/Engine/RayTracing/SurfaceBsdfSampling.hlsli"

namespace PathLighting
{
	// The distance of a ray that leaves the scene: the largest one a half-float texture can hold.
	static const float SkyHitDistance = 65504.0f;

	struct Result
	{
		float3 DiffuseContribution;
		float3 SpecularContribution;
		// How far the reflection on the primary surface travels; zero for a path that its diffuse lobe started
		// (DLSS-RR Integration Guide, section 3.4.9).
		float SpecularHitDistance;
	};

	struct Throughput
	{
		float3 Diffuse;
		float3 Specular;
		bool bSpecularChain;

		// Each lobe starts its own path weight. Both then follow the same sampled direction.
		bool ApplyScatter(SurfaceBsdf::DirectionSample scatter, uint bounceIndex)
		{
			const bool bPrimaryBounce = bounceIndex == 0u;
			if (bPrimaryBounce)
			{
				scatter.DiffuseThroughput *= float(PathEvaluateDiffuse != 0u);
				scatter.SpecularThroughput *= float(PathEvaluateSpecular != 0u);
			}

			const float3 combined = scatter.DiffuseThroughput + scatter.SpecularThroughput;
			const bool bHasThroughput = any(combined > 0.0f);
			if (!bHasThroughput)
			{
				return false;
			}

			Diffuse *= bPrimaryBounce ? scatter.DiffuseThroughput : combined;
			Specular *= bPrimaryBounce ? scatter.SpecularThroughput : combined;
			bSpecularChain = bSpecularChain && scatter.bSpecularLobe;
			return true;
		}

		// Russian roulette starts at the third bounce (PBRT-v4 13.4).
		float SurvivalProbability(uint bounceIndex)
		{
			const float3 throughput = Diffuse + Specular;
			const float redGreenMax = max(throughput.r, throughput.g);
			const float brightest = max(redGreenMax, throughput.b);
			const float survivalProbability = bounceIndex < 2u ? 1.0f : saturate(brightest);
			return survivalProbability;
		}

		bool ContinueAfterScatter(SurfaceBsdf::DirectionSample scatter, uint bounceIndex, float roulette)
		{
			const bool bApplyScatter = ApplyScatter(scatter, bounceIndex);
			if (!bApplyScatter)
			{
				return false;
			}

			const float survivalProbability = SurvivalProbability(bounceIndex);
			const bool bTerminatePath = roulette > survivalProbability;
			if (bTerminatePath)
			{
				return false;
			}

			Diffuse /= survivalProbability;
			Specular /= survivalProbability;
			return true;
		}

		void AccumulateRadiance(inout Result result, float3 radiance)
		{
			result.DiffuseContribution += Diffuse * radiance;
			result.SpecularContribution += Specular * radiance;
		}

		void AccumulateSky(inout Result result, float3 skyRadiance)
		{
			AccumulateRadiance(result, skyRadiance);

			if (bSpecularChain)
			{
				result.SpecularHitDistance = SkyHitDistance;
			}
		}

		void AccumulateSurface(inout Result result, SolidTransport::Segment segment, float3 directLighting)
		{
			const SurfaceMaterial material = segment.Hit.Surface.Material;
			const float3 emission = material.Opacity * segment.Hit.Surface.Emissive;
			AccumulateRadiance(result, emission + directLighting);

			// Like RTXPT, the reflection distance continues through smooth glass to the object seen through it.
			if (bSpecularChain)
			{
				result.SpecularHitDistance += segment.Distance;
				bSpecularChain = material.bRefractive && material.Roughness == 0.0f;
			}
		}
	};
}
