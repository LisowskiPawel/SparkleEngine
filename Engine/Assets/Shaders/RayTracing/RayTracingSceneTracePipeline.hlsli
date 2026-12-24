#ifndef SPARKLE_RAY_TRACING_SCENE_TRACE_PIPELINE_HLSLI
#define SPARKLE_RAY_TRACING_SCENE_TRACE_PIPELINE_HLSLI

#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"
#include "/Engine/RayTracing/RayTracingShaderTableLayout.hlsli"

RayTracingTraceResult TraceSceneRay(RaytracingAccelerationStructure sceneTlas, RayDesc ray, uint rayFlags, uint instanceMask)
{
	RayTracingTraceResult payload = (RayTracingTraceResult) 0;
	payload.RayT = ray.TMax;

	TraceRay(sceneTlas, rayFlags, instanceMask, RayShaderTable::SurfaceRayContribution, RayShaderTable::GeometryMultiplier, RayShaderTable::SurfaceMissIndex, ray, payload);

	return payload;
}

#endif
