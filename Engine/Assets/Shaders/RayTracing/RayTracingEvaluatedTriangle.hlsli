// A hit triangle with its vertices skinned, and the object position and vertex frame interpolated across it.

#pragma once

#include "/Engine/Geometry/Skinning.hlsli"
#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/RayTracing/RayTracingHitData.hlsli"

struct RayTracingEvaluatedTriangle
{
	SkinnedVertexAttributes V0;
	SkinnedVertexAttributes V1;
	SkinnedVertexAttributes V2;
};

SkinnedVertexAttributes EvaluateRayTracingVertex(RayTracingHitTriangle hitTriangle, uint corner, MeshInstanceData mesh, StructuredBuffer<JointMatrixData> joints)
{
	const RayTracingHitVertex vertex = hitTriangle.Vertices[corner];
	const SkinnedVertexAttributes bindVertex = {vertex.ObjectPosition, vertex.ObjectVertexNormal, vertex.ObjectTangent};
	return ApplySkinning(mesh, hitTriangle.VertexIndices[corner], bindVertex, SkinInfluences, joints);
}

RayTracingEvaluatedTriangle EvaluateRayTracingTriangle(RayTracingHitTriangle hitTriangle, MeshInstanceData mesh, StructuredBuffer<JointMatrixData> joints)
{
	RayTracingEvaluatedTriangle result;
	result.V0 = EvaluateRayTracingVertex(hitTriangle, 0u, mesh, joints);
	result.V1 = EvaluateRayTracingVertex(hitTriangle, 1u, mesh, joints);
	result.V2 = EvaluateRayTracingVertex(hitTriangle, 2u, mesh, joints);
	return result;
}

float3 InterpolateObjectPosition(RayTracingEvaluatedTriangle hitTriangle, float3 weights)
{
	precise float3 edge1 = hitTriangle.V1.ObjectPosition - hitTriangle.V0.ObjectPosition;
	precise float3 edge2 = hitTriangle.V2.ObjectPosition - hitTriangle.V0.ObjectPosition;
	precise float3 objectPosition = hitTriangle.V0.ObjectPosition + mad(weights.y, edge1, weights.z * edge2);
	return objectPosition;
}

SurfaceFrame EvaluateRayTracingFrame(RayTracingEvaluatedTriangle evaluatedTriangle, float3 weights, MeshInstanceData mesh, float3 outwardWorldTriangleNormal, float3 tangentPixelNormal, float faceSign)
{
	const float3 objectVertexNormal = mul(weights, float3x3(evaluatedTriangle.V0.ObjectVertexNormal, evaluatedTriangle.V1.ObjectVertexNormal, evaluatedTriangle.V2.ObjectVertexNormal));
	const float4 objectTangent = mul(weights, float3x4(evaluatedTriangle.V0.ObjectTangent, evaluatedTriangle.V1.ObjectTangent, evaluatedTriangle.V2.ObjectTangent));

	float3 worldVertexNormal;
	float4 worldTangent;
	TransformVertexFrame(mesh, objectVertexNormal, objectTangent, worldVertexNormal, worldTangent);
	return BuildSurfaceFrame(outwardWorldTriangleNormal, worldVertexNormal, worldTangent, tangentPixelNormal, faceSign);
}
