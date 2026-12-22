#pragma once

#include "Resources/OwnedStructuredBuffer.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"
#include "Scene/GpuScene/RayTracing/RenderGpuRayTracingPayloadBuilder.h"

#include <limits>

class RhiResourceService;

class RenderGpuRayTracing final
{
public:
	RenderGpuRayTracing(RhiResourceService& resources, const GpuMeshCache& meshes) noexcept;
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

	void UpdateTopology(const RenderGpuRayTracingPayloads& payloads);
	TopologyStorage m_topology;
	RhiResourceService& m_resourceService;
	const GpuMeshCache& m_meshes;
	std::uint64_t m_geometryRevision = (std::numeric_limits<std::uint64_t>::max)();
	std::uint64_t m_workTopologyHash = (std::numeric_limits<std::uint64_t>::max)();
};
