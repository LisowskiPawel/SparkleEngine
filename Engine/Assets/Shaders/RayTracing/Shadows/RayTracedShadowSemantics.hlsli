#ifndef SPARKLE_RAY_TRACED_SHADOW_SEMANTICS_HLSLI
#define SPARKLE_RAY_TRACED_SHADOW_SEMANTICS_HLSLI

#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowSignals.hlsli"

namespace ShadowRays
{
	static const uint ShadowInstanceMask = 0xFFu;
	static const uint ShadowRayFlags = RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES;
	static const float MinimumShadowTMin = 0.001f;

	bool PrepareDirectLightShadow(
	    float3 positionWorld,
	    float3 normalWorld,
	    LightSampling::DirectLightSample lightSample,
	    bool bCastsShadow,
	    out RayDesc ray,
	    out ShadowVisibilitySample immediateSignal)
	{
		ray = (RayDesc) 0;
		immediateSignal = BuildShadowSignal(false, 0.0f, 0.0f);
		if (!lightSample.bValid)
		{
			return false;
		}

		const bool bShadowsEnabled = lightSample.bIsDirectional ? RayTracedDirectionalShadowsEnabled != 0u : RayTracedLocalLightShadowsEnabled != 0u;
		const bool bLocalLightTooClose = !lightSample.bIsDirectional && lightSample.Distance <= MinimumShadowTMin;
		const bool bCanTrace = bCastsShadow && bShadowsEnabled;
		const float maxDistance = lightSample.bIsDirectional ? RayTracedShadowMaxDistance : lightSample.Distance;
		immediateSignal = BuildShadowSignal(false, maxDistance, maxDistance);
		if (!bCanTrace || bLocalLightTooClose)
		{
			return false;
		}

		ray.Origin = positionWorld + normalize(normalWorld) * RayTracedShadowNormalBias;
		ray.Direction = lightSample.DirectionWorld;
		ray.TMax = lightSample.bIsDirectional ? RayTracedShadowMaxDistance : max(lightSample.Distance - MinimumShadowTMin, MinimumShadowTMin);
		ray.TMin = MinimumShadowTMin;
		return true;
	}

}

#endif
