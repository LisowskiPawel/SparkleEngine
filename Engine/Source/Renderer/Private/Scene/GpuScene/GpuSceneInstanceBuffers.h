// The frame's mesh instances and their joint matrices as the per-frame GPU tables draws and hits read.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"
#include "Scene/GpuScene/PersistentStructuredBuffer.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <array>
#include <span>
#include <vector>

struct MeshInstance;
struct RenderGeometry;

class GpuSceneInstanceBuffers final
{
public:
	explicit GpuSceneInstanceBuffers(RhiResourceAllocator& resources) noexcept;

	GpuSceneInstanceBufferViews Update(const RenderGeometry& geometry, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex);

private:
	struct FrameBuffers final
	{
		PersistentStructuredBuffer MeshInstances;
		PersistentStructuredBuffer MeshInstanceSlots;
		PersistentStructuredBuffer JointMatrices;
		PersistentStructuredBuffer PreviousJointMatrices;
	};

	void WriteMeshInstanceRows(std::span<const MeshInstance> meshInstances);

	RhiResourceAllocator& m_resources;

	// One row per object slot, so a row keeps its place while other instances come and go.
	std::vector<MeshInstanceData> m_meshInstanceRows;
	// A frame in flight keeps reading its own tables while the next frame writes another set.
	std::array<FrameBuffers, kRhiMaxFrameSlotCount> m_frames;
};
