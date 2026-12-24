#ifndef SPARKLE_RAY_TRACING_EVALUATED_TRIANGLE_HLSLI
#define SPARKLE_RAY_TRACING_EVALUATED_TRIANGLE_HLSLI

#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

#include "/Engine/Geometry/Basis.hlsli"
#include "/Engine/Geometry/Skinning.hlsli"
#include "/Engine/RayTracing/RayTracingHitData.hlsli"

struct RayTracingEvaluatedTriangle
{
	SkinnedVertexAttributes V0;
	SkinnedVertexAttributes V1;
	SkinnedVertexAttributes V2;
};

RayTracingEvaluatedTriangle EvaluateRayTracingTriangle(RayTracingHitTriangle hitTriangle, MeshInstanceData mesh, StructuredBuffer<JointMatrixData> joints)
{
	const RayTracingHitVertex v0 = hitTriangle.V0;
	const RayTracingHitVertex v1 = hitTriangle.V1;
	const RayTracingHitVertex v2 = hitTriangle.V2;

	const RayTracingEvaluatedTriangle result = {
	    ApplySkinning(mesh, hitTriangle.VertexIndices.x, v0.Position, v0.Normal, v0.Tangent.xyz, joints),
	    ApplySkinning(mesh, hitTriangle.VertexIndices.y, v1.Position, v1.Normal, v1.Tangent.xyz, joints),
	    ApplySkinning(mesh, hitTriangle.VertexIndices.z, v2.Position, v2.Normal, v2.Tangent.xyz, joints)};
	return result;
}

float3 InterpolateRayTracingPosition(RayTracingEvaluatedTriangle hitTriangle, float3 weights)
{
	precise float3 edge1 = hitTriangle.V1.Position - hitTriangle.V0.Position;
	precise float3 edge2 = hitTriangle.V2.Position - hitTriangle.V0.Position;
	precise float3 position = hitTriangle.V0.Position + mad(weights.y, edge1, weights.z * edge2);
	return position;
}

void BuildRayTracingShadingFrame(
    RayTracingHitTriangle hitTriangle,
    RayTracingEvaluatedTriangle evaluatedTriangle,
    MeshInstanceData mesh,
    float3 outwardGeometricNormal,
    out float3 vertexNormal,
    out float3 tangentWorld,
    out float3 bitangentWorld)
{
	const float3 weights = hitTriangle.BarycentricWeights;
	const float3 localNormal = evaluatedTriangle.V0.Normal * weights.x + evaluatedTriangle.V1.Normal * weights.y + evaluatedTriangle.V2.Normal * weights.z;
	const float3 localTangent = evaluatedTriangle.V0.Tangent * weights.x + evaluatedTriangle.V1.Tangent * weights.y + evaluatedTriangle.V2.Tangent * weights.z;
	const float interpolatedTangentSign = hitTriangle.V0.Tangent.w * weights.x + hitTriangle.V1.Tangent.w * weights.y + hitTriangle.V2.Tangent.w * weights.z;
	const float tangentSign = interpolatedTangentSign >= 0.0f ? 1.0f : -1.0f;

	vertexNormal = normalize(mul((float3x3) mesh.WorldInverseMatrix, localNormal));
	tangentWorld = normalize(mul(localTangent, (float3x3) mesh.WorldMatrix));

	if (dot(vertexNormal, outwardGeometricNormal) < 0.0f)
	{
		vertexNormal = -vertexNormal;
	}

	tangentWorld = OrthonormalizeTangent(tangentWorld, vertexNormal);
	bitangentWorld = ComputeBitangentFromSign(vertexNormal, tangentWorld, tangentSign);
}

#endif
