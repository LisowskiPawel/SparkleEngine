// Checks a mesh asset and derives what the GPU needs from it before upload.

#pragma once

#include "GameFramework/Public/Rendering/RenderAssetHandles.h"
#include "Assets/Public/Scene/Meshes/MeshSkinningData.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

struct GpuMeshPreparedData final
{
	ImmutableRenderMeshHandle Source;
	DirectX::XMFLOAT3 LocalBoundsMin = {};
	DirectX::XMFLOAT3 LocalBoundsMax = {};
	std::vector<VertexSkinInfluenceData> GpuSkinInfluences;

	std::uint64_t GetDecodedByteSize() const noexcept;
	std::uint64_t GetResidentByteSize() const noexcept;
};

std::uint64_t CalculateGpuMeshDecodedByteSize(const ImmutableRenderMeshHandle& source);
GpuMeshPreparedData PrepareGpuMesh(const ImmutableRenderMeshHandle& source);
VertexSkinInfluenceData ConvertGpuMeshSkinInfluence(const VertexSkinInfluence& influence) noexcept;
