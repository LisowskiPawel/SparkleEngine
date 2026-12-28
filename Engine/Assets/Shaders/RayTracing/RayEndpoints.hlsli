// Where a ray may start on a surface: bounds the error of the surface position and moves the origin past it.

#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/RayTracing/RayTracingEvaluatedTriangle.hlsli"

// The object-space hit point, its world transform and the bound on their rounding error follow van Antwerpen 2023,
// "Solving Self-Intersection Artifacts in DirectX Raytracing" (NVIDIA technical blog), constants included.
namespace RayEndpoints
{
	static const float ReconstructionError = 0x1.0p-24f;
	static const float TriangleIntersectionError = 0x1.800006p-23f;
	static const float TransformError = 0x1.000004p-23f;

	float3 TransformObjectToWorldPosition(float3 objectPosition, row_major float4x4 objectToWorldMatrix)
	{
		precise float3 yzContribution;
		yzContribution.x = mad(objectPosition.y, objectToWorldMatrix._21, objectPosition.z * objectToWorldMatrix._31);
		yzContribution.y = mad(objectPosition.y, objectToWorldMatrix._22, objectPosition.z * objectToWorldMatrix._32);
		yzContribution.z = mad(objectPosition.y, objectToWorldMatrix._23, objectPosition.z * objectToWorldMatrix._33);

		precise float3 result;
		result.x = objectToWorldMatrix._41 + mad(objectPosition.x, objectToWorldMatrix._11, yzContribution.x);
		result.y = objectToWorldMatrix._42 + mad(objectPosition.x, objectToWorldMatrix._12, yzContribution.y);
		result.z = objectToWorldMatrix._43 + mad(objectPosition.x, objectToWorldMatrix._13, yzContribution.z);
		return result;
	}

	// The triangle plane determines both the side of a hit and the projection of its position error.
	void EvaluateTrianglePlane(
		RayTracingEvaluatedTriangle evaluatedTriangle,
		MeshInstanceData mesh,
		float3 objectPosition,
		float3 worldPosition,
		out float3 worldTriangleNormal,
		out float worldPositionError)
	{
		const float3 edge1 = evaluatedTriangle.V1.ObjectPosition - evaluatedTriangle.V0.ObjectPosition;
		const float3 edge2 = evaluatedTriangle.V2.ObjectPosition - evaluatedTriangle.V0.ObjectPosition;
		const float3 extent3 = abs(edge1) + abs(edge2) + abs(abs(edge1) - abs(edge2));
		const float extent = max(extent3.x, max(extent3.y, extent3.z));
		const float3 objectError = ReconstructionError * abs(evaluatedTriangle.V0.ObjectPosition) + TriangleIntersectionError * extent;

		const float3x3 worldLinear = (float3x3) mesh.ObjectToWorldMatrix;
		const float3 worldTranslation = float3(mesh.ObjectToWorldMatrix._41, mesh.ObjectToWorldMatrix._42, mesh.ObjectToWorldMatrix._43);

		const float3 worldError = TriangleIntersectionError * mul(abs(objectPosition), abs(worldLinear)) + TransformError * abs(worldTranslation);

		const float3 objectTriangleNormal = cross(edge1, edge2);
		const float3 unnormalizedWorldTriangleNormal = mul((float3x3) mesh.WorldToObjectMatrix, objectTriangleNormal);
		const float inverseNormalLength = rsqrt(dot(unnormalizedWorldTriangleNormal, unnormalizedWorldTriangleNormal));
		worldTriangleNormal = unnormalizedWorldTriangleNormal * inverseNormalLength;

		const float worldOffset = dot(abs(worldTriangleNormal), worldError);
		const float objectOffset = inverseNormalLength * dot(abs(objectTriangleNormal), objectError);
		const float4 objectTriangleNormalMagnitude = float4(abs(objectTriangleNormal), 0.0f);
		const float4 traversalProjection = mul(abs(mesh.WorldToObjectMatrix), objectTriangleNormalMagnitude);

		const float baseOffset = worldOffset + objectOffset;
		const float4 traversalSensitivity = TransformError * inverseNormalLength * traversalProjection;
		worldPositionError = baseOffset + dot(float4(abs(worldPosition), 1.0f), traversalSensitivity);
	}

	float3 OffsetSurface(float3 worldPosition, float3 worldTriangleNormal, float worldPositionError, float3 worldDirection)
	{
		const float side = dot(worldDirection, worldTriangleNormal) >= 0.0f ? 1.0f : -1.0f;
		precise float3 result = mad(side * worldPositionError, worldTriangleNormal, worldPosition);
		return result;
	}

	RayDesc Continuation(float3 worldPosition, float3 worldTriangleNormal, float worldPositionError, float3 worldDirection)
	{
		RayDesc ray;
		ray.Origin = OffsetSurface(worldPosition, worldTriangleNormal, worldPositionError, worldDirection);
		ray.Direction = worldDirection;
		ray.TMin = 0.0f;
		ray.TMax = FLT_MAX;
		return ray;
	}
}
