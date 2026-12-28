// Deforms a vertex by the joints of its skinned mesh instance.

#pragma once

#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

struct SkinnedVertexAttributes
{
	float3 Position;
	float3 Normal;
	float3 Tangent;
};

// Normals transform by the cofactor matrix, which stays valid under non-uniform scale and needs no inverse
// (Lengyel 2016, "Foundations of Game Engine Development", volume 1, section 3.5).
float3 TransformSkinnedNormal(const float3 normal, const float4x4 skinningMatrix)
{
	const float3x3 linearTransform = (float3x3) skinningMatrix;
	const float3 cofactor0 = cross(linearTransform[1], linearTransform[2]);
	const float3 cofactor1 = cross(linearTransform[2], linearTransform[0]);
	const float3 cofactor2 = cross(linearTransform[0], linearTransform[1]);
	const float3x3 cofactorMatrix = float3x3(cofactor0, cofactor1, cofactor2);
	const float determinant = dot(linearTransform[0], cofactorMatrix[0]);
	if (abs(determinant) <= 1.0e-8f)
	{
		return normalize(mul(normal, linearTransform));
	}

	return normalize(mul(normal, cofactorMatrix) * (determinant < 0.0f ? -1.0f : 1.0f));
}

bool IsSkinnedMeshInstance(const MeshInstanceData meshInstance)
{
	return (meshInstance.Flags & MeshInstanceFlag_Skinned) != 0u && meshInstance.JointMatrixOffset != InvalidMeshInstanceJointMatrixOffset;
}

float4x4 LoadSkinningMatrix(const MeshInstanceData meshInstance, const uint vertexIndex, StructuredBuffer<JointMatrixData> joints)
{
	const VertexSkinInfluenceData influence = SkinInfluences[vertexIndex];
	const uint4 joints0 = meshInstance.JointMatrixOffset + influence.JointIndices0;
	const uint4 joints1 = meshInstance.JointMatrixOffset + influence.JointIndices1;
	float4x4 skinningMatrix = (float4x4) 0.0f;

	[unroll]
	for (uint index = 0u; index < 4u; ++index)
	{
		skinningMatrix += joints[joints0[index]].Matrix * influence.JointWeights0[index];
		skinningMatrix += joints[joints1[index]].Matrix * influence.JointWeights1[index];
	}
	return skinningMatrix;
}

SkinnedVertexAttributes ApplySkinning(const MeshInstanceData meshInstance, const uint vertexIndex, SkinnedVertexAttributes attributes, StructuredBuffer<JointMatrixData> joints)
{
	if (IsSkinnedMeshInstance(meshInstance))
	{
		const float4x4 skinningMatrix = LoadSkinningMatrix(meshInstance, vertexIndex, joints);
		attributes.Position = mul(float4(attributes.Position, 1.0f), skinningMatrix).xyz;
		attributes.Normal = TransformSkinnedNormal(attributes.Normal, skinningMatrix);
		attributes.Tangent = normalize(mul(attributes.Tangent, (float3x3) skinningMatrix));
	}
	return attributes;
}
