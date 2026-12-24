#ifndef SPARKLE_RAY_TRACING_SCENE_TRACE_INLINE_HLSLI
#define SPARKLE_RAY_TRACING_SCENE_TRACE_INLINE_HLSLI

#include "/Engine/RayTracing/RayTracingMaterialSampling.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

RayTracingTraceResult TraceSceneRay(RaytracingAccelerationStructure sceneTlas, RayDesc ray, uint rayFlags, uint instanceMask)
{
	RayQuery<RAY_FLAG_NONE> query;
	query.TraceRayInline(sceneTlas, rayFlags | RAY_FLAG_SKIP_CLOSEST_HIT_SHADER, instanceMask, ray);
	while (query.Proceed())
	{
		const bool bNonOpaqueCandidate = query.CandidateType() == CANDIDATE_NON_OPAQUE_TRIANGLE;
		if (!bNonOpaqueCandidate)
		{
			continue;
		}

		const uint instanceId = query.CandidateInstanceID();
		const uint primitiveIndex = query.CandidatePrimitiveIndex();
		const float2 barycentrics = query.CandidateTriangleBarycentrics();
		const bool bFrontFace = query.CandidateTriangleFrontFace();
		const bool bCandidateAlphaAccepted = ResolveRayTracingCandidateAlpha(instanceId, primitiveIndex, barycentrics, bFrontFace);

		if (bCandidateAlphaAccepted)
		{
			query.CommitNonOpaqueTriangleHit();
		}
	}

	RayTracingTraceResult result = (RayTracingTraceResult) 0;
	result.RayT = ray.TMax;
	if (query.CommittedStatus() == COMMITTED_TRIANGLE_HIT)
	{
		result.Hit = 1u;
		result.FrontFace = query.CommittedTriangleFrontFace() ? 1u : 0u;
		result.RayT = query.CommittedRayT();
		result.InstanceId = query.CommittedInstanceID();
		result.PrimitiveIndex = query.CommittedPrimitiveIndex();
		result.Barycentrics = query.CommittedTriangleBarycentrics();
	}

	return result;
}

#endif
