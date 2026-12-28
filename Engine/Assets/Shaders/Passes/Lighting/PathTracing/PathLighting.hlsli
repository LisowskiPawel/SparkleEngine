// Trace one path from the surface the camera sees and gather its reflected and transmitted light.

#pragma once

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/Sky.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/Passes/Lighting/PrimaryPathSurface.hlsli"
#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialHit.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathSampling.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathDirectLighting.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathThroughput.hlsli"

Texture2D SkyTexture;
Texture2D SecondSkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;
RaytracingAccelerationStructure SceneTlas;

namespace PathLighting
{
	PathSurface MakeHitSurface(RayTracingHitSurfaceData hit, float3 directionWorld, bool bFrontFace)
	{
		PathSurface surface = (PathSurface) 0;
		surface.PositionWorld = hit.PositionWorld;
		surface.PositionError = hit.PositionError;
		surface.WorldGeometricNormal = hit.Frame.WorldGeometricNormal;
		surface.ViewDirectionWorld = -directionWorld;
		surface.WorldPixelNormal = FaceShadingNormalToViewer(hit.Frame.WorldPixelNormal, surface.ViewDirectionWorld);
		surface.Material = hit.Surface.Material;

		// As in OptiX rtigo3, triangle facing selects the IOR ratio before sampling reflection or refraction.
		if (surface.Material.bRefractive && !bFrontFace)
		{
			surface.Material.RelativeIor = rcp(surface.Material.RelativeIor);
		}

		return surface;
	}

	Result TraceSurfacePath(PathSurface surface, Seed seed)
	{
		Result result = (Result) 0;
		Throughput throughput = {1.0f.xxx, 1.0f.xxx, true};

		[loop]
		for (uint bounceIndex = 0u; bounceIndex < PathBounceCount; ++bounceIndex)
		{
			const ScatterSamples random = GenerateScatterSamples(seed, bounceIndex);
			const SurfaceBsdf::DirectionSample scatter = SurfaceBsdf::Sample(surface, random.Lobe, random.Direction);
			const bool bContinueAfterScatter = throughput.ContinueAfterScatter(scatter, bounceIndex, random.Roulette);
			if (!bContinueAfterScatter)
			{
				break;
			}

			const RayDesc ray = RayEndpoints::Continuation(surface.PositionWorld, surface.WorldGeometricNormal, surface.PositionError, scatter.DirectionWorld);
			const RayTracingTraceResult trace = TraceSceneRay(SceneTlas, ray, RAY_FLAG_CULL_BACK_FACING_TRIANGLES, RayTracingInstanceMaskAll);
			const bool bMissed = trace.Hit == 0u;
			if (bMissed)
			{
				const float3 skyRadiance = SampleSkyRadiance(SkyTexture, SecondSkyTexture, SamplerLinearNoMipWrapClampClamp, scatter.DirectionWorld);
				throughput.AccumulateSky(result, skyRadiance);
				break;
			}

			const bool bEvaluatePreviousPosition = false;
			const RayTracingHitSurfaceData hit = ReconstructRayTracingHitSurface(trace, bEvaluatePreviousPosition);
			surface = MakeHitSurface(hit, scatter.DirectionWorld, trace.FrontFace != 0u);

			const float3 directLighting = SampleDirectLighting(SceneTlas, surface, seed, bounceIndex);
			throughput.AccumulateSurface(result, hit.Surface, trace.RayT, directLighting);
		}

		return result;
	}
}
