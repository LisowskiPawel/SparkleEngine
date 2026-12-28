// The hit group and miss shader of scene rays: they report the closest surface and resolve alpha-masked candidates.

#include "/Engine/RayTracing/RayTracingMaterialSampling.hlsli"
#include "/Engine/RayTracing/RayTracingTraceResult.hlsli"

[shader("miss")]
void RayTracingMaterialMiss(inout RayTracingTraceResult payload)
{
	payload.Hit = 0u;
}

[shader("closesthit")]
void RayTracingMaterialClosestHit(inout RayTracingTraceResult payload, BuiltInTriangleIntersectionAttributes attributes)
{
	payload.RayT = RayTCurrent();
	payload.InstanceId = InstanceID();
	payload.PrimitiveIndex = PrimitiveIndex();
	payload.Barycentrics = attributes.barycentrics;
	payload.Hit = 1u;
	payload.FrontFace = HitKind() == HIT_KIND_TRIANGLE_FRONT_FACE ? 1u : 0u;
}

[shader("anyhit")]
void RayTracingMaterialAnyHit(inout RayTracingTraceResult payload, BuiltInTriangleIntersectionAttributes attributes)
{
	const uint instanceId = InstanceID();
	const uint primitiveIndex = PrimitiveIndex();
	const bool bFrontFace = HitKind() == HIT_KIND_TRIANGLE_FRONT_FACE;
	const bool bCandidateAlphaRejected = !ResolveRayTracingCandidateAlpha(instanceId, primitiveIndex, attributes.barycentrics, bFrontFace);

	if (bCandidateAlphaRejected)
	{
		IgnoreHit();
	}
}
