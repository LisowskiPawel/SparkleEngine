#ifndef SPARKLE_RAY_TRACING_PATH_LIGHTING_HLSLI
#define SPARKLE_RAY_TRACING_PATH_LIGHTING_HLSLI

#include "/Engine/Resources/FrameUniformData.hlsli"

#include "/Engine/Lighting/Sky.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"
#include "/Engine/Passes/Lighting/Restir/Indirect/PathSampling.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialHit.hlsli"
#include "/Engine/Passes/Lighting/Restir/Indirect/RayTracingHitLighting.hlsli"

namespace PathLighting
{
	struct Result
	{
		float3 DiffuseContribution;
		float3 SpecularContribution;
		float3 FirstHitPositionWorld;
		bool bFirstRayHit;
	};

	float3 ReweightSurvivingPath(float3 throughput, float survivalProbability)
	{
		return survivalProbability < 1.0f ? throughput / survivalProbability : throughput;
	}

	Result TraceSurfacePath(GBufferSurface primarySurface, uint2 pixelCoord, uint sampleIndex, uint randomFrameIndex)
	{
		Result result = (Result) 0;
		const bool bEvaluatePrimaryDiffuse = RestirIndirectEvaluateDiffuse != 0u;
		const bool bEvaluatePrimarySpecular = RestirIndirectEvaluateSpecular != 0u;

		const GBufferData gBuffer = primarySurface.GBuffer;
		const float3 viewDirection = SurfaceViewDirectionOrNormal(primarySurface);
		RayTracingPathSurface
		    surface = BuildPrimaryRayTracingPathSurface(primarySurface.PositionWorld, gBuffer.NormalWorld, viewDirection, gBuffer.BaseColor, gBuffer.Roughness, gBuffer.Metallic, gBuffer.DielectricF0);
		float3 throughput = 1.0f.xxx;
		float3 diffuseThroughput = 0.0f.xxx;
		float3 specularThroughput = 0.0f.xxx;

		[loop]
		for (uint bounceIndex = 0u; bounceIndex < RestirIndirectBounceCount; ++bounceIndex)
		{
			const PathSampling::RandomSamples randomSamples = PathSampling::GenerateRandomSamples(pixelCoord, bounceIndex, sampleIndex, randomFrameIndex);
			const bool bEvaluateDiffuse = bounceIndex != 0u || bEvaluatePrimaryDiffuse;
			const bool bEvaluateSpecular = bounceIndex != 0u || bEvaluatePrimarySpecular;
			const PathSample::DirectionSample sample = PathSampling::SampleBSDF(surface, randomSamples, bEvaluateDiffuse, bEvaluateSpecular);

			if (!sample.bHasSupport)
			{
				break;
			}

			const float3 bounceThroughput = sample.DiffuseThroughput + sample.SpecularThroughput;
			throughput *= bounceThroughput;

			const float survivalProbability = PathSampling::RussianRouletteSurvivalProbability(throughput, bounceIndex);
			if (survivalProbability <= 0.0f || randomSamples.Roulette > survivalProbability)
			{
				break;
			}
			throughput = ReweightSurvivingPath(throughput, survivalProbability);

			const RayDesc ray = RayEndpoints::Continuation(surface.PositionWorld, surface.GeometricNormalWorld, surface.PositionError, sample.DirectionWorld);
			const RayTracingTraceResult trace = TraceSceneRay(SceneTlas, ray, RAY_FLAG_CULL_BACK_FACING_TRIANGLES, 0xFFu);
			const bool bEvaluatePreviousPosition = false;
			const RayTracingHitSurfaceData hitSurface = ReconstructRayTracingHitSurface(trace, bEvaluatePreviousPosition);

			float3 incidentRadiance = 0.0f.xxx;
			if (hitSurface.bValid)
			{
				incidentRadiance = ShadeRayTracingHitIncidentRadiance(hitSurface, sample.DirectionWorld, sampleIndex, bounceIndex, randomFrameIndex);
				if (bounceIndex == 0u)
				{
					result.bFirstRayHit = true;
					result.FirstHitPositionWorld = hitSurface.PositionWorld;
				}
			}
			else if (trace.Hit == 0u)
			{
				incidentRadiance = SampleSkyRadiance(SkyTexture, SamplerLinearNoMipWrapClampClamp, sample.DirectionWorld);
			}

			if (bEvaluatePrimaryDiffuse)
			{
				diffuseThroughput = bounceIndex == 0u ? sample.DiffuseThroughput : diffuseThroughput * bounceThroughput;
				diffuseThroughput = ReweightSurvivingPath(diffuseThroughput, survivalProbability);
				result.DiffuseContribution += diffuseThroughput * incidentRadiance;
			}
			if (bEvaluatePrimarySpecular)
			{
				specularThroughput = bounceIndex == 0u ? sample.SpecularThroughput : specularThroughput * bounceThroughput;
				specularThroughput = ReweightSurvivingPath(specularThroughput, survivalProbability);
				result.SpecularContribution += specularThroughput * incidentRadiance;
			}

			if (!hitSurface.bValid)
			{
				break;
			}

			surface = BuildHitRayTracingPathSurface(hitSurface, sample.DirectionWorld);
		}

		return result;
	}

}

#endif
