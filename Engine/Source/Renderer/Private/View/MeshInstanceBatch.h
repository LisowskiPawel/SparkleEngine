// The mesh instances a view draws, grouped into the instanced draws that render them.

#pragma once

#include "Meshes/GpuMeshHandle.h"

#include <cstdint>
#include <vector>

// One instanced draw: instances that share a mesh, a material and a way of being drawn.
struct MeshInstanceBatch final
{
	GpuMeshHandle Mesh;
	std::uint32_t MaterialSlot = 0;
	std::uint32_t FirstInstance = 0;
	std::uint32_t InstanceCount = 0;

	// False while a skinned instance of the batch has no joint matrices yet; such a batch is not drawn.
	bool bSkinningReady = true;
	bool bMirrored = false;
};

struct MeshInstanceBatchList final
{
	// The object slot of every drawn instance; a batch draws a contiguous run of them.
	std::vector<std::uint32_t> RasterInstanceSlots;
	// Opaque and alpha-tested instances, solid glass among them.
	std::vector<MeshInstanceBatch> Batches;
	// One blended instance each, from the farthest to the nearest, which is the order they blend in.
	std::vector<MeshInstanceBatch> BlendedBatches;
};
