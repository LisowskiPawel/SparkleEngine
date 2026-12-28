// The scene geometry buffers that ray hits read, and the triangle a hit lands on.

#pragma once

#include "/Engine/Resources/MaterialShaderData.hlsli"
#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

// Matches the byte layout of VertexData used by cooked meshes and raster input.
struct RayTracingHitVertex
{
	float3 Position;
	float2 TexCoord0;
	float4 Color;
	float3 Normal;
	float4 Tangent;
};

struct RayTracingHitInstance
{
	uint FirstVertex;
	uint FirstIndex;
};

StructuredBuffer<RayTracingHitVertex> RayTracingHitVertices : register(t4096, space1);
StructuredBuffer<uint> RayTracingHitIndices : register(t4097, space1);
StructuredBuffer<RayTracingHitInstance> RayTracingHitInstances : register(t4098, space1);

struct RayTracingHitTriangle
{
	MaterialShaderData Material;
	float3 BarycentricWeights;
	uint3 VertexIndices;
	RayTracingHitVertex Vertices[3];
	float2 TexCoord0;
	float4 Color;
};

RayTracingHitTriangle LoadRayTracingHitTriangle(uint instanceId, uint primitiveIndex, float2 barycentrics)
{
	RayTracingHitTriangle hitTriangle;
	const RayTracingHitInstance instance = RayTracingHitInstances[instanceId];
	hitTriangle.Material = SceneMaterials[MeshInstances[instanceId].MaterialSlot];
	hitTriangle.BarycentricWeights = float3(1.0f - barycentrics.x - barycentrics.y, barycentrics);
	hitTriangle.TexCoord0 = 0.0f.xx;
	hitTriangle.Color = 0.0f.xxxx;

	[unroll]
	for (uint corner = 0u; corner < 3u; ++corner)
	{
		const uint vertexIndex = instance.FirstVertex + RayTracingHitIndices[instance.FirstIndex + primitiveIndex * 3u + corner];
		const RayTracingHitVertex vertex = RayTracingHitVertices[vertexIndex];
		hitTriangle.VertexIndices[corner] = vertexIndex;
		hitTriangle.Vertices[corner] = vertex;
		hitTriangle.TexCoord0 += vertex.TexCoord0 * hitTriangle.BarycentricWeights[corner];
		hitTriangle.Color += vertex.Color * hitTriangle.BarycentricWeights[corner];
	}

	return hitTriangle;
}
