// The mesh instance and skinning records shared with the CPU, and the scene buffers that hold them.

#pragma once

struct MeshInstanceData
{
	row_major float4x4 ObjectToWorldMatrix;
	row_major float4x4 PreviousObjectToWorldMatrix;
	row_major float4x4 WorldToObjectMatrix;

	uint MaterialSlot;
	uint Flags;
	uint JointMatrixOffset;
	uint GpuSceneSlot;
};

static const uint MeshInstanceFlag_Skinned = 1u << 0u;
// Set when the world matrix turns the instance into its mirror image.
static const uint MeshInstanceFlag_Mirrored = 1u << 1u;
static const uint InvalidMeshInstanceJointMatrixOffset = 0xFFFFFFFFu;

struct VertexSkinInfluenceData
{
	uint4 JointIndices0;
	uint4 JointIndices1;
	float4 JointWeights0;
	float4 JointWeights1;
};

struct JointMatrixData
{
	row_major float4x4 Matrix;
};

StructuredBuffer<MeshInstanceData> MeshInstances : register(t4100, space1);
StructuredBuffer<uint> MeshInstanceSlots;
StructuredBuffer<VertexSkinInfluenceData> SkinInfluences;
StructuredBuffer<JointMatrixData> JointMatrices;
StructuredBuffer<JointMatrixData> PreviousJointMatrices;
