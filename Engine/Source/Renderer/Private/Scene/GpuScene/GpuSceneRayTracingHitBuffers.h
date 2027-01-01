// The vertices and indices a ray hit reads to shade the surface it struck, for every mesh instance of the frame.

#pragma once

#include "Scene/GpuScene/GpuSceneBuffers.h"

#include <cstdint>
#include <optional>
#include <span>

class GpuMeshCache;
struct MeshInstance;

class GpuSceneRayTracingHitBuffers final
{
public:
	GpuSceneRayTracingHitBuffers(RhiResourceAllocator& resources, const GpuMeshCache& meshes) noexcept;

	GpuSceneHitGeometryBufferViews Update(std::span<const MeshInstance> instances);

private:
	void Rebuild(std::span<const MeshInstance> instances);

	RhiResourceAllocator& m_resources;
	const GpuMeshCache& m_meshes;
	OwnedStructuredBuffer m_vertices;
	OwnedStructuredBuffer m_skinInfluences;
	OwnedStructuredBuffer m_indices;
	OwnedStructuredBuffer m_instances;

	// Which instances and meshes the buffers were built from; they are rebuilt only when that set changes.
	std::optional<std::uint64_t> m_builtInstanceSetHash;
};
