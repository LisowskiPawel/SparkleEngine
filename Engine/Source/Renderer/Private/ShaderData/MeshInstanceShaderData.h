// Mesh instances and their skinning as the shaders read them.

#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <limits>

struct MeshInstanceData
{
	DirectX::XMFLOAT4X4 ObjectToWorldMatrix;
	DirectX::XMFLOAT4X4 PreviousObjectToWorldMatrix;
	DirectX::XMFLOAT4X4 WorldToObjectMatrix;
	uint32_t MaterialSlot = 0;
	uint32_t Flags = 0;
	uint32_t JointMatrixOffset = 0;
	uint32_t GpuSceneSlot = 0;
};

static_assert(sizeof(MeshInstanceData) == 208, "MeshInstanceData must match the HLSL structured-buffer stride");

inline constexpr std::uint32_t MeshInstanceFlag_Skinned = 1u << 0u;
inline constexpr std::uint32_t MeshInstanceFlag_Mirrored = 1u << 1u;
inline constexpr std::uint32_t kInvalidMeshInstanceJointMatrixOffset = (std::numeric_limits<std::uint32_t>::max)();

struct VertexSkinInfluenceData
{
	DirectX::XMUINT4 JointIndices0 = {0, 0, 0, 0};
	DirectX::XMUINT4 JointIndices1 = {0, 0, 0, 0};
	DirectX::XMFLOAT4 JointWeights0 = {0.0f, 0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT4 JointWeights1 = {0.0f, 0.0f, 0.0f, 0.0f};
};

static_assert(sizeof(VertexSkinInfluenceData) == 64, "VertexSkinInfluenceData must match the HLSL structured-buffer stride");

struct JointMatrixData
{
	DirectX::XMFLOAT4X4 Matrix;
};

static_assert(sizeof(JointMatrixData) == 64, "JointMatrixData must match the HLSL structured-buffer stride");
