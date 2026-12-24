#ifndef SPARKLE_RAY_TRACED_SHADOW_TRACE_HLSLI
#define SPARKLE_RAY_TRACED_SHADOW_TRACE_HLSLI

#include "/Engine/RayTracing/Shadows/RayTracedShadowSemantics.hlsli"

namespace ShadowRays
{
	ShadowVisibilitySample TraceShadowRay(RaytracingAccelerationStructure sceneTlas, RayDesc ray)
	{
		const RayTracingTraceResult trace = TraceSceneRay(sceneTlas, ray, ShadowRayFlags, ShadowInstanceMask);
		return BuildShadowSignal(trace.Hit != 0u, trace.RayT, ray.TMax);
	}
}

ShadowVisibilitySample TraceDirectLightSample(RaytracingAccelerationStructure sceneTlas, float3 positionWorld, float3 normalWorld, LightSampling::DirectLightSample lightSample, bool bCastsShadow)
{
	RayDesc ray;
	ShadowVisibilitySample signal;
	if (ShadowRays::PrepareDirectLightShadow(positionWorld, normalWorld, lightSample, bCastsShadow, ray, signal))
	{
		return ShadowRays::TraceShadowRay(sceneTlas, ray);
	}

	return signal;
}

#endif
