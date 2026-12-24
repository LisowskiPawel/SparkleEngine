#pragma once

#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

float TraceDirectLightVisibility(RaytracingAccelerationStructure sceneTlas, float3 positionWorld, float3 normalWorld, LightSampling::DirectLightSample lightSample)
{
	const float minimumDistance = 0.001f;
	const bool bShadowsEnabled = lightSample.bIsDirectional ? RayTracedDirectionalShadowsEnabled != 0u : RayTracedLocalLightShadowsEnabled != 0u;
	const float maximumDistance = lightSample.bIsDirectional ? RayTracedShadowMaxDistance : lightSample.Distance - minimumDistance;
	const bool bCastsShadow = lightSample.bCastsShadow && bShadowsEnabled;
	if (!bCastsShadow || maximumDistance <= minimumDistance)
	{
		return 1.0f;
	}

	const RayDesc ray = {positionWorld + normalWorld * RayTracedShadowNormalBias, minimumDistance, lightSample.DirectionWorld, maximumDistance};
	const uint occlusionRayFlags = RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH;
	return TraceSceneRay(sceneTlas, ray, occlusionRayFlags, 0xFFu).Hit != 0u ? 0.0f : 1.0f;
}
