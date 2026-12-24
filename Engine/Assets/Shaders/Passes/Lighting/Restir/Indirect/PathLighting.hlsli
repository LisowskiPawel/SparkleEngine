#pragma once

#include "/Engine/Lighting/Sky.hlsli"
#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"
#include "/Engine/Passes/Lighting/Restir/Indirect/PathSampling.hlsli"
#include "/Engine/RayTracing/PathBsdf.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialHit.hlsli"
#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"

Texture2D SkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;
RaytracingAccelerationStructure SceneTlas;

#include "/Engine/Passes/Lighting/Restir/Indirect/RayTracingHitLighting.hlsli"

namespace PathLighting
{
	struct Result
	{
		float3 DiffuseContribution;
		float3 SpecularContribution;
		// Zero when the first ray leaves the scene.
		float FirstHitDistance;
	};

	Result TraceSurfacePath(GBufferSurface primarySurface, uint2 pixelCoord, uint sampleIndex, uint randomFrameIndex)
	{
		const float primaryPositionError = 0x1.0p-23f * dot(abs(primarySurface.NormalWorld), abs(primarySurface.PositionWorld));
		RayTracingPathSurface surface =
		    {primarySurface.PositionWorld, primaryPositionError, primarySurface.NormalWorld, primarySurface.NormalWorld, primarySurface.ViewDirectionWorld, primarySurface.Material};

		Result result = (Result) 0;
		// The primary lobe that starts the path owns everything it gathers later.
		float3 diffuseThroughput = 1.0f.xxx;
		float3 specularThroughput = 1.0f.xxx;

		[loop]
		for (uint bounceIndex = 0u; bounceIndex < RestirIndirectBounceCount; ++bounceIndex)
		{
			const bool bPrimaryBounce = bounceIndex == 0u;
			const bool bEvaluateDiffuse = !bPrimaryBounce || RestirIndirectEvaluateDiffuse != 0u;
			const bool bEvaluateSpecular = !bPrimaryBounce || RestirIndirectEvaluateSpecular != 0u;
			const PathSampling::RandomSamples random = PathSampling::GenerateRandomSamples(pixelCoord, bounceIndex, sampleIndex, randomFrameIndex);
			const float diffuseMass = PathSampling::DiffuseLobeProbability(surface.Material);
			const PathBsdf::DirectionSample sample = PathBsdf::Sample(surface, diffuseMass, random.Lobe, random.Direction, bEvaluateDiffuse, bEvaluateSpecular);
			if (!sample.bHasSupport)
			{
				break;
			}

			const float3 bounceThroughput = sample.DiffuseThroughput + sample.SpecularThroughput;
			diffuseThroughput *= bPrimaryBounce ? sample.DiffuseThroughput : bounceThroughput;
			specularThroughput *= bPrimaryBounce ? sample.SpecularThroughput : bounceThroughput;

			const float survivalProbability = PathSampling::RussianRouletteSurvivalProbability(diffuseThroughput + specularThroughput, bounceIndex);
			if (random.Roulette > survivalProbability)
			{
				break;
			}
			diffuseThroughput /= survivalProbability;
			specularThroughput /= survivalProbability;

			const RayDesc ray = RayEndpoints::Continuation(surface.PositionWorld, surface.GeometricNormalWorld, surface.PositionError, sample.DirectionWorld);
			const RayTracingTraceResult trace = TraceSceneRay(SceneTlas, ray, RAY_FLAG_CULL_BACK_FACING_TRIANGLES, 0xFFu);
			const bool bEvaluatePreviousPosition = false;
			const RayTracingHitSurfaceData hitSurface = ReconstructRayTracingHitSurface(trace, bEvaluatePreviousPosition);

			float3 incidentRadiance = 0.0f.xxx;
			if (hitSurface.bValid)
			{
				incidentRadiance = ShadeRayTracingHitIncidentRadiance(hitSurface, sample.DirectionWorld, sampleIndex, bounceIndex, randomFrameIndex);
			}
			else if (trace.Hit == 0u)
			{
				incidentRadiance = SampleSkyRadiance(SkyTexture, SamplerLinearNoMipWrapClampClamp, sample.DirectionWorld);
			}
			result.DiffuseContribution += diffuseThroughput * incidentRadiance;
			result.SpecularContribution += specularThroughput * incidentRadiance;

			if (!hitSurface.bValid)
			{
				break;
			}
			if (bPrimaryBounce)
			{
				result.FirstHitDistance = distance(hitSurface.PositionWorld, primarySurface.PositionWorld);
			}

			const RayTracingPathSurface nextSurface =
			    {hitSurface.PositionWorld, hitSurface.PositionError, hitSurface.GeometricNormalWorld, hitSurface.NormalWorld, -sample.DirectionWorld, hitSurface.Surface.Material};
			surface = nextSurface;
		}
		return result;
	}
}
