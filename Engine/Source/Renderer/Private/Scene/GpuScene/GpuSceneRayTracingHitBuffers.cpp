#include "PCH.h"
#include "Scene/GpuScene/GpuSceneRayTracingHitBuffers.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Hash/FnvHash.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingTopologyLogger, "Renderer.RayTracingTopology");

GpuSceneRayTracingHitBuffers::GpuSceneRayTracingHitBuffers(RhiResourceService& resources, const GpuMeshCache& meshes) noexcept :
	m_resourceService(resources),
	m_meshes(meshes)
{
}

RenderSceneGpuRayTracingBindings GpuSceneRayTracingHitBuffers::Update(const PreparedRenderScene& preparedScene)
{
	std::uint64_t topologyHash = Hash::ContinueFnv1a64Value(Hash::kFnv64OffsetBasis, preparedScene.primitives.size());
	for (const auto& primitive : preparedScene.primitives)
	{
		topologyHash = Hash::ContinueFnv1a64Value(topologyHash, primitive.Object.GetValue());
	}
	topologyHash = Hash::FinalizeFnv1a64(topologyHash);
	if (preparedScene.geometryRevision != m_geometryRevision || topologyHash != m_workTopologyHash || !m_topology.Vertices)
	{
		const RayTracingHitGeometry payloads = BuildRayTracingHitGeometry(preparedScene, m_meshes);
		UpdateTopology(payloads);
		m_geometryRevision = preparedScene.geometryRevision;
		m_workTopologyHash = topologyHash;
	}

	return RenderSceneGpuRayTracingBindings{
		.Vertices = GpuSceneBufferView::FromBuffer(m_topology.Vertices),
		.SkinInfluences = GpuSceneBufferView::FromBuffer(m_topology.SkinInfluences),
		.Indices = GpuSceneBufferView::FromBuffer(m_topology.Indices),
		.Instances = GpuSceneBufferView::FromBuffer(m_topology.Instances)
	};
}

void GpuSceneRayTracingHitBuffers::UpdateTopology(const RayTracingHitGeometry& payloads)
{
	TopologyStorage next{
		.Vertices = OwnedStructuredBuffer::Upload(m_resourceService, std::span(payloads.Vertices), L"RayTracingHitVertices"),
		.SkinInfluences = OwnedStructuredBuffer::Upload(m_resourceService, std::span(payloads.SkinInfluences), L"RayTracingHitSkinInfluences"),
		.Indices = OwnedStructuredBuffer::Upload(m_resourceService, std::span(payloads.Indices), L"RayTracingHitIndices"),
		.Instances = OwnedStructuredBuffer::Upload(m_resourceService, std::span(payloads.Instances), L"RayTracingHitInstances")
	};
	if (!next.Vertices || !next.SkinInfluences || !next.Indices || !next.Instances)
	{
		Diagnostics::Fatal(g_rayTracingTopologyLogger, __FILE__, __LINE__, "Ray-tracing topology allocation or upload failed.");
	}
	// Each topology buffer is written once. Its replacement retires with the old queue uses.
	m_topology = std::move(next);
}

void GpuSceneRayTracingHitBuffers::Reset() noexcept
{
	m_topology = {};
	m_geometryRevision = (std::numeric_limits<std::uint64_t>::max)();
	m_workTopologyHash = (std::numeric_limits<std::uint64_t>::max)();
}
