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

	float3 TransformPosition(float3 position, row_major float4x4 transform)
	{
		precise float3 yzContribution;
		yzContribution.x = mad(position.y, transform._21, position.z * transform._31);
		yzContribution.y = mad(position.y, transform._22, position.z * transform._32);
		yzContribution.z = mad(position.y, transform._23, position.z * transform._33);

		precise float3 result;
		result.x = transform._41 + mad(position.x, transform._11, yzContribution.x);
		result.y = transform._42 + mad(position.x, transform._12, yzContribution.y);
		result.z = transform._43 + mad(position.x, transform._13, yzContribution.z);
		return result;
	}

	float3 TransformGeometricNormal(float3 normalObject, MeshInstanceData mesh)
	{
		const float3 transformedNormal = mul((float3x3) mesh.WorldInverseMatrix, normalObject);
		const float3 transformGeometricNormal = transformedNormal * rsqrt(dot(transformedNormal, transformedNormal));
		return transformGeometricNormal;
	}

	float SurfaceErrorBound(RayTracingEvaluatedTriangle evaluatedTriangle, MeshInstanceData mesh, float3 positionObject, float3 positionWorld, float3 normalObject)
	{
		const float3 edge1 = evaluatedTriangle.V1.Position - evaluatedTriangle.V0.Position;
		const float3 edge2 = evaluatedTriangle.V2.Position - evaluatedTriangle.V0.Position;
		const float3 extent3 = abs(edge1) + abs(edge2) + abs(abs(edge1) - abs(edge2));
		const float extent = max(extent3.x, max(extent3.y, extent3.z));
		const float3 objectError = ReconstructionError * abs(evaluatedTriangle.V0.Position) + TriangleIntersectionError * extent;

		const float3x3 worldLinear = (float3x3) mesh.WorldMatrix;
		const float3 worldTranslation = float3(mesh.WorldMatrix._41, mesh.WorldMatrix._42, mesh.WorldMatrix._43);

		const float3 worldError = TriangleIntersectionError * mul(abs(positionObject), abs(worldLinear)) + TransformError * abs(worldTranslation);

		const float3 transformedNormal = mul((float3x3) mesh.WorldInverseMatrix, normalObject);
		const float inverseNormalLength = rsqrt(dot(transformedNormal, transformedNormal));
		const float3 normalWorld = transformedNormal * inverseNormalLength;

		const float worldOffset = dot(abs(normalWorld), worldError);
		const float objectOffset = inverseNormalLength * dot(abs(normalObject), objectError);
		const float4 objectNormalMagnitude = float4(abs(normalObject), 0.0f);
		const float4 traversalProjection = mul(abs(mesh.WorldInverseMatrix), objectNormalMagnitude);

		const float baseOffset = worldOffset + objectOffset;
		const float4 traversalSensitivity = TransformError * inverseNormalLength * traversalProjection;
		const float surfaceErrorBound = baseOffset + dot(float4(abs(positionWorld), 1.0f), traversalSensitivity);
		return surfaceErrorBound;
	}

	float3 OffsetSurface(float3 position, float3 geometricNormal, float errorBound, float3 direction)
	{
		const float side = dot(direction, geometricNormal) >= 0.0f ? 1.0f : -1.0f;
		precise float3 result = mad(side * errorBound, geometricNormal, position);
		return result;
	}

	RayDesc Continuation(float3 position, float3 geometricNormal, float errorBound, float3 direction)
	{
		RayDesc ray;
		ray.Origin = OffsetSurface(position, geometricNormal, errorBound, direction);
		ray.Direction = direction;
		ray.TMin = 0.0f;
		ray.TMax = FLT_MAX;
		return ray;
	}
}
