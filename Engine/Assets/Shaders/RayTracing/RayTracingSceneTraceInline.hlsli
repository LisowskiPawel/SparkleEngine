// Traces a scene ray with an inline ray query, resolving alpha-masked candidates itself.

#pragma once

#include "/Engine/RayTracing/RayTracingInstanceMasks.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialSampling.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

RayTracingTraceResult TraceSceneRay(RaytracingAccelerationStructure sceneTlas, RayDesc ray, uint rayFlags, uint instanceMask)
{
	RayQuery<RAY_FLAG_NONE> query;
	query.TraceRayInline(sceneTlas, rayFlags, instanceMask, ray);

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

	const bool bHitTriangle = query.CommittedStatus() == COMMITTED_TRIANGLE_HIT;
	if (bHitTriangle)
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
