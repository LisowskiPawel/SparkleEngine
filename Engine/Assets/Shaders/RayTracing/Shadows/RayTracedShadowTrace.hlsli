// Traces how much of a light sample reaches a surface point past opaque and transparent surfaces.

#pragma once

#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/RayTracing/TransparentLayers.hlsli"

RayDesc MakeShadowRay(float3 positionWorld, float3 offsetWorld, LightSampling::DirectLightSample lightSample)
{
	RayDesc ray = {positionWorld + offsetWorld, 0.0f, lightSample.DirectionWorld, RayTracedShadowMaxDistance};
	if (!lightSample.bIsDirectional)
	{
		// The moved start aims at the same light point again and ends just before the lamp's own surface, by the share of the
		// distance that PBRT-v4 takes (ray.h, SpawnRayTo; util/math.h, ShadowEpsilon).
		const float shadowEpsilon = 0.0001f;
		const float3 toLight = lightSample.DirectionWorld * lightSample.Distance - offsetWorld;
		const float distanceToLight = length(toLight);
		ray.Direction = toLight / distanceToLight;
		ray.TMax = distanceToLight * (1.0f - shadowEpsilon);
	}

	return ray;
}

float3 TraceDirectLightVisibility(RaytracingAccelerationStructure sceneTlas, float3 positionWorld, float3 offsetWorld, LightSampling::DirectLightSample lightSample, RayMedium medium)
{
	const bool bCastsShadow = lightSample.bCastsShadow && RayTracedShadowsEnabled != 0u;
	if (!bCastsShadow)
	{
		return 1.0f.xxx;
	}

	const RayDesc ray = MakeShadowRay(positionWorld, offsetWorld, lightSample);
	const uint occlusionRayFlags = RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH;
	const bool bBlocked = TraceSceneRay(sceneTlas, ray, occlusionRayFlags, RayTracingInstanceMaskOpaque).Hit != 0u;
	const float3 traceDirectLightVisibility = bBlocked ? 0.0f.xxx : TransparentLayers::TraceTransmittance(sceneTlas, ray, medium);
	return traceDirectLightVisibility;
}
