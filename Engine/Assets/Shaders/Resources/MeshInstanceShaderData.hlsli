#pragma once

struct MeshInstanceData
{
	row_major float4x4 WorldMatrix;
	row_major float4x4 PreviousWorldMatrix;
	row_major float4x4 WorldInverseMatrix;
	// XMStoreFloat3x4 stores three columns of the row-vector normal matrix.
	column_major float4x3 WorldInverseTranspose;
	uint MaterialSlot;
	uint Flags;
	uint JointMatrixOffset;
	uint GpuSceneSlot;
};

static const uint MeshInstanceFlag_Skinned = 1u << 0u;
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

StructuredBuffer<MeshInstanceData> MeshInstances;
StructuredBuffer<uint> MeshInstanceSlots;
StructuredBuffer<VertexSkinInfluenceData> SkinInfluences;
StructuredBuffer<JointMatrixData> JointMatrices;
StructuredBuffer<JointMatrixData> PreviousJointMatrices;
