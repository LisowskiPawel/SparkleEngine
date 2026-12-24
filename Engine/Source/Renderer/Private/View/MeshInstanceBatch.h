#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"

#include <cstdint>
#include <vector>

enum class RenderMaterialClassification : std::uint8_t
{
	Opaque,
	AlphaTested,
	Rejected
};

struct MeshInstanceBatch final
{
	GpuMeshHandle Mesh;
	std::uint32_t materialSlot = 0;
	std::uint32_t firstInstance = 0;
	std::uint32_t instanceCount = 0;
	SceneMeshKind meshKind = SceneMeshKind::Static;
	bool bSkinningReady = true;
};

struct MeshInstanceBatchBuildResult final
{
	std::vector<std::uint32_t> RasterInstanceSlots;
	std::vector<MeshInstanceBatch> Batches;
};
