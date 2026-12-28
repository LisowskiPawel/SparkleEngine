// Deforms a vertex by the joints of its skinned mesh instance.

#pragma once

#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

struct SkinnedVertexAttributes
{
	float3 ObjectPosition;
	float3 ObjectVertexNormal;
	float4 ObjectTangent;
};

// Normals transform by the cofactor matrix, which stays valid under non-uniform scale and needs no inverse
// (Lengyel 2016, "Foundations of Game Engine Development", volume 1, section 3.5).
float3 SkinObjectVertexNormal(const float3 objectVertexNormal, const float4x4 skinningMatrix)
{
	const float3x3 linearTransform = (float3x3) skinningMatrix;
	const float3 cofactor0 = cross(linearTransform[1], linearTransform[2]);
	const float3 cofactor1 = cross(linearTransform[2], linearTransform[0]);
	const float3 cofactor2 = cross(linearTransform[0], linearTransform[1]);
	const float3x3 cofactorMatrix = float3x3(cofactor0, cofactor1, cofactor2);

	const float determinant = dot(linearTransform[0], cofactorMatrix[0]);
	const bool bSingularTransform = abs(determinant) <= 1.0e-8f;
	if (bSingularTransform)
	{
		const float3 transformedObjectVertexNormal = mul(objectVertexNormal, linearTransform);
		const float3 skinnedObjectVertexNormal = normalize(transformedObjectVertexNormal);
		return skinnedObjectVertexNormal;
	}

	const float3 skinnedObjectVertexNormal = normalize(mul(objectVertexNormal, cofactorMatrix) * (determinant < 0.0f ? -1.0f : 1.0f));
	return skinnedObjectVertexNormal;
}

bool IsSkinnedMeshInstance(const MeshInstanceData meshInstance)
{
	const bool bSkinnedMeshInstance = (meshInstance.Flags & MeshInstanceFlag_Skinned) != 0u && meshInstance.JointMatrixOffset != InvalidMeshInstanceJointMatrixOffset;
	return bSkinnedMeshInstance;
}

float4x4 LoadSkinningMatrix(const MeshInstanceData meshInstance, VertexSkinInfluenceData influence, StructuredBuffer<JointMatrixData> joints)
{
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

SkinnedVertexAttributes ApplySkinning(
	const MeshInstanceData meshInstance,
	const uint vertexIndex,
	SkinnedVertexAttributes attributes,
	StructuredBuffer<VertexSkinInfluenceData> influences,
	StructuredBuffer<JointMatrixData> joints)
{
	if (IsSkinnedMeshInstance(meshInstance))
	{
		const float4x4 skinningMatrix = LoadSkinningMatrix(meshInstance, influences[vertexIndex], joints);
		attributes.ObjectPosition = mul(float4(attributes.ObjectPosition, 1.0f), skinningMatrix).xyz;
		attributes.ObjectVertexNormal = SkinObjectVertexNormal(attributes.ObjectVertexNormal, skinningMatrix);
		const float3 skinnedObjectTangent = mul(attributes.ObjectTangent.xyz, (float3x3) skinningMatrix);
		attributes.ObjectTangent.xyz = normalize(skinnedObjectTangent);
	}

	return attributes;
}
