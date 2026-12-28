// Traces a scene ray through the ray tracing pipeline, whose hit shaders fill the trace result.

#pragma once

#include "/Engine/RayTracing/RayTracingInstanceMasks.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

// The shader table holds one hit group per instance and one miss shader.
namespace RayShaderTable
{
	static const uint SurfaceRayContribution = 0u;
	static const uint GeometryMultiplier = 1u;
	static const uint SurfaceMissIndex = 0u;
}

RayTracingTraceResult TraceSceneRay(RaytracingAccelerationStructure sceneTlas, RayDesc ray, uint rayFlags, uint instanceMask)
{
	RayTracingTraceResult payload = (RayTracingTraceResult) 0;
	payload.RayT = ray.TMax;
	TraceRay(sceneTlas, rayFlags, instanceMask, RayShaderTable::SurfaceRayContribution, RayShaderTable::GeometryMultiplier, RayShaderTable::SurfaceMissIndex, ray, payload);
	return payload;
}
