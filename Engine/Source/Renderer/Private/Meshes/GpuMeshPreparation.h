// Checks a mesh asset and derives what the GPU needs from it before upload.

#pragma once

#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

struct GpuMeshPreparedData final
{
	DirectX::XMFLOAT3 LocalBoundsMin = {};
	DirectX::XMFLOAT3 LocalBoundsMax = {};
	std::vector<VertexSkinInfluenceData> GpuSkinInfluences;
};

// What the prepared influences of the mesh occupy, on the CPU and on the GPU alike; none for a static mesh.
std::uint64_t CalculateSkinInfluenceBytes(const Mesh& mesh) noexcept;
GpuMeshPreparedData PrepareGpuMesh(const Mesh& mesh);
VertexSkinInfluenceData ConvertGpuMeshSkinInfluence(const VertexSkinInfluence& influence) noexcept;
