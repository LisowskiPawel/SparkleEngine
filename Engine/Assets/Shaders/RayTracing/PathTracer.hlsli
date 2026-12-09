#ifndef SPARKLE_RAY_TRACING_PATH_TRACER_HLSLI
#define SPARKLE_RAY_TRACING_PATH_TRACER_HLSLI

#include "/Engine/RayTracing/PathSurface.hlsli"
#include "/Engine/RayTracing/RayTracingPathSample.hlsli"

namespace PathTracer
{
	struct PathState
	{
		float3 OriginWorld;
		float3 DirectionWorld;
		float3 Throughput;
		uint SurfaceDepth;
	};

	void AddRadiance(inout float3 contribution, float3 throughput, float3 radiance)
	{
		contribution += throughput * radiance;
	}

	void ApplySurvivalCompensation(inout float3 throughput, float survivalProbability)
	{
		throughput /= survivalProbability;
	}

	void ApplyDirectionSample(inout PathState path, PathSample::DirectionSample sample)
	{
		path.Throughput *= sample.DiffuseThroughput + sample.SpecularThroughput;
		path.DirectionWorld = sample.DirectionWorld;
		++path.SurfaceDepth;
	}
}

#endif
