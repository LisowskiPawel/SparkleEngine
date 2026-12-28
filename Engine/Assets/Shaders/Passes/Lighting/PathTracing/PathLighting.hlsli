// Trace one path from the surface the camera sees and gather its reflected and transmitted light.

#pragma once

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/Sky.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/Passes/Lighting/PrimaryPathSurface.hlsli"
#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"
#include "/Engine/RayTracing/SolidTransport.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathSampling.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathDirectLighting.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathThroughput.hlsli"

Texture2D SkyTexture;
Texture2D SecondSkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;
RaytracingAccelerationStructure SceneTlas;

namespace PathLighting
{
	SolidTransport::Segment TraceScatteredRay(PathSurface surface, float3 directionWorld)
	{
		const RayDesc ray = RayEndpoints::Continuation(surface.PositionWorld, surface.GeometricNormalWorld, surface.PositionError, directionWorld);
		const RayMedium medium = surface.MediumForDirection(directionWorld);
		const SolidTransport::Segment traceScatteredRay = SolidTransport::TraceSegment(SceneTlas, ray, RayTracingInstanceMaskAll, medium);
		return traceScatteredRay;
	}

	PathSurface MakeHitSurface(SolidTransport::Segment segment, float3 directionWorld)
	{
		const RayTracingHitSurfaceData hit = segment.Hit;
		const bool bBlendedOverBackground = false;
		const PathSurface surface = {
			hit.PositionWorld,
			hit.PositionError,
			hit.GeometricNormalWorld,
			segment.NormalWorld,
			-directionWorld,
			hit.Surface.Material,
			segment.IncidentMedium,
			segment.TransmittedMedium,
			bBlendedOverBackground};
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

			const SolidTransport::Segment segment = TraceScatteredRay(surface, scatter.DirectionWorld);
			if (!segment.bFound)
			{
				const float3 skyRadiance = SampleSkyRadiance(SkyTexture, SecondSkyTexture, SamplerLinearNoMipWrapClampClamp, scatter.DirectionWorld);
				throughput.AccumulateSky(result, skyRadiance);
				break;
			}

			surface = MakeHitSurface(segment, scatter.DirectionWorld);
			const float3 directLighting = SampleDirectLighting(SceneTlas, surface, seed, bounceIndex);
			throughput.AccumulateSurface(result, segment, directLighting);
		}

		return result;
	}
}
