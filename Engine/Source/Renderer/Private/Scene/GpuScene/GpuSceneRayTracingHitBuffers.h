#pragma once

#include "Resources/OwnedStructuredBuffer.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"
#include "Scene/GpuScene/RayTracingHitGeometryBuilder.h"

#include <limits>

class RhiResourceService;

class GpuSceneRayTracingHitBuffers final
{
public:
	GpuSceneRayTracingHitBuffers(RhiResourceService& resources, const GpuMeshCache& meshes) noexcept;
	RenderSceneGpuRayTracingBindings Update(const PreparedRenderScene& preparedScene);
	void Reset() noexcept;

private:
	struct TopologyStorage final
	{
		OwnedStructuredBuffer Vertices;
		OwnedStructuredBuffer SkinInfluences;
		OwnedStructuredBuffer Indices;
		OwnedStructuredBuffer Instances;
	};

	void UpdateTopology(const RayTracingHitGeometry& payloads);
	TopologyStorage m_topology;
	RhiResourceService& m_resourceService;
	const GpuMeshCache& m_meshes;
	std::uint64_t m_geometryRevision = (std::numeric_limits<std::uint64_t>::max)();
	std::uint64_t m_workTopologyHash = (std::numeric_limits<std::uint64_t>::max)();
};
