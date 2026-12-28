// A hit triangle with its vertices skinned, and the position and shading normal interpolated across it.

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
	const SkinnedVertexAttributes bindVertex = {vertex.Position, vertex.Normal, vertex.Tangent.xyz};
	const SkinnedVertexAttributes rayTracingVertex = ApplySkinning(mesh, hitTriangle.VertexIndices[corner], bindVertex, joints);
	return rayTracingVertex;
}

RayTracingEvaluatedTriangle EvaluateRayTracingTriangle(RayTracingHitTriangle hitTriangle, MeshInstanceData mesh, StructuredBuffer<JointMatrixData> joints)
{
	RayTracingEvaluatedTriangle result;
	result.V0 = EvaluateRayTracingVertex(hitTriangle, 0u, mesh, joints);
	result.V1 = EvaluateRayTracingVertex(hitTriangle, 1u, mesh, joints);
	result.V2 = EvaluateRayTracingVertex(hitTriangle, 2u, mesh, joints);
	return result;
}

float3 InterpolateRayTracingPosition(RayTracingEvaluatedTriangle hitTriangle, float3 weights)
{
	precise float3 edge1 = hitTriangle.V1.Position - hitTriangle.V0.Position;
	precise float3 edge2 = hitTriangle.V2.Position - hitTriangle.V0.Position;
	precise float3 position = hitTriangle.V0.Position + mad(weights.y, edge1, weights.z * edge2);
	return position;
}

float3 EvaluateRayTracingShadingNormal(
	RayTracingHitTriangle hitTriangle,
	RayTracingEvaluatedTriangle evaluatedTriangle,
	MeshInstanceData mesh,
	float3 outwardGeometricNormal,
	float3 normalTangent,
	out float3 tangentWorld)
{
	const float3 weights = hitTriangle.BarycentricWeights;
	const float3 localNormal = mul(weights, float3x3(evaluatedTriangle.V0.Normal, evaluatedTriangle.V1.Normal, evaluatedTriangle.V2.Normal));
	const float3 localTangent = mul(weights, float3x3(evaluatedTriangle.V0.Tangent, evaluatedTriangle.V1.Tangent, evaluatedTriangle.V2.Tangent));
	const float tangentSign = dot(weights, float3(hitTriangle.Vertices[0].Tangent.w, hitTriangle.Vertices[1].Tangent.w, hitTriangle.Vertices[2].Tangent.w));

	const float3 worldNormal = mul((float3x3) mesh.WorldInverseMatrix, localNormal);
	const float3 transformedNormal = normalize(worldNormal);
	const float3 vertexNormal = AlignToGeometricNormal(transformedNormal, outwardGeometricNormal);

	const float3 transformedTangent = mul(localTangent, (float3x3) mesh.WorldMatrix);
	const float3 unitTangent = normalize(transformedTangent);
	tangentWorld = OrthonormalizeTangent(unitTangent, vertexNormal);
	const float worldSign = TransformTangentSign(tangentSign, mesh);
	const float3 rayTracingShadingNormal = TransformTangentNormalToWorld(normalTangent, vertexNormal, tangentWorld, worldSign);
	return rayTracingShadingNormal;
}
