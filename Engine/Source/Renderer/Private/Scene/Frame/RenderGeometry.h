// The mesh instances, poses and material rows used for visibility, draws and ray tracing.

#pragma once

#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "GameFramework/Public/Rendering/RenderObjectId.h"
#include "Meshes/GpuMeshHandle.h"
#include "Scene/Materials/GpuMaterialTable.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <DirectXMath.h>

#include <cstdint>
#include <memory>
#include <vector>

struct MeshInstance final
{
	RenderObjectId Object;
	GpuMeshHandle Mesh;
	SceneMeshKind MeshKind = SceneMeshKind::Static;
	std::uint32_t MaterialSlot = 0;
	std::uint64_t SkeletonAssetId = 0;
	std::uint32_t JointMatrixOffset = kInvalidMeshInstanceJointMatrixOffset;
	DirectX::XMFLOAT4X4 ObjectToWorldMatrix = {};
	DirectX::XMFLOAT4X4 PreviousObjectToWorldMatrix = {};
	DirectX::XMFLOAT3 LocalBoundsMin = {};
	DirectX::XMFLOAT3 LocalBoundsMax = {};

	// A negative scale turns the winding of the rasterized triangles around (glTF 2.0, section 3.7.4).
	bool bMirrored = false;
};

struct RenderGeometry final
{
	// Ordered by ascending object slot.
	std::vector<MeshInstance> MeshInstances;
	std::vector<DirectX::XMFLOAT4X4> JointMatrices;
	std::vector<DirectX::XMFLOAT4X4> PreviousJointMatrices;

	// Materials must survive a scene change while the GPU is still using this frame.
	std::shared_ptr<const GpuMaterialTable> MaterialTable;
};
