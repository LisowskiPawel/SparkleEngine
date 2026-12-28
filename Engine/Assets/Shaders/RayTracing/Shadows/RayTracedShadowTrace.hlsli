// Traces how much of a light sample reaches a surface point past opaque and transparent surfaces.

#pragma once

#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/RayTracing/TransparentLayers.hlsli"

// Opaque surfaces block the light. Each transparent one passes the share a viewer would see through it, except on the way to
// an emissive triangle: there the ray that the glass passes on or refracts hits the light itself and carries it. The offset
// moves the start past the position error of the surface, as for a scattered ray, so both meet the same occluders.
float3 TraceDirectLightVisibility(RaytracingAccelerationStructure sceneTlas, float3 positionWorld, float3 offsetWorld, LightSampling::DirectLightSample lightSample, InteriorList interior)
{
	const bool bCastsShadow = lightSample.bCastsShadow && RayTracedShadowsEnabled != 0u;
	if (!bCastsShadow)
	{
		return 1.0f.xxx;
	}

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
	const uint occlusionRayFlags = RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH;
	if (lightSample.CompetingPdfW > 0.0f)
	{
		// Inside a solid the light is absorbed on the way and passes hidden boundaries, as it does for a scattered ray.
		if (!interior.IsEmpty())
		{
			const SolidTransport::Segment segment = SolidTransport::TraceSegment(sceneTlas, ray, RayTracingInstanceMaskAll, interior);
			return segment.bFound ? 0.0f.xxx : segment.Transmittance * interior.Transmittance(ray.TMax - segment.Distance);
		}
		// Paths pass the back of one-sided surfaces, so this ray does too.
		const uint sharedRayFlags = occlusionRayFlags | RAY_FLAG_CULL_BACK_FACING_TRIANGLES;
		const bool bHidden = TraceSceneRay(sceneTlas, ray, sharedRayFlags, RayTracingInstanceMaskAll).Hit != 0u;
		return bHidden ? 0.0f.xxx : 1.0f.xxx;
	}

	const bool bBlocked = TraceSceneRay(sceneTlas, ray, occlusionRayFlags, RayTracingInstanceMaskOpaque).Hit != 0u;
	return bBlocked ? 0.0f.xxx : TransparentLayers::TraceTransmittance(sceneTlas, ray, interior);
}
