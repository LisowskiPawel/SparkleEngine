#include "PCH.h"
#include "Scene/GpuScene/RayTracing/RenderGpuRayTracing.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingTopologyLogger, "Renderer.RayTracingTopology");

RenderGpuRayTracing::RenderGpuRayTracing(RhiResourceService& resources, const GpuMeshCache& meshes) noexcept :
	m_resourceService(resources),
	m_meshes(meshes)
{
}

RenderSceneGpuRayTracingBindings RenderGpuRayTracing::Update(const PreparedRenderScene& preparedScene)
{
	std::uint64_t topologyHash = Hash::ContinueFnv1a64Value(Hash::kFnv64OffsetBasis, preparedScene.primitives.size());
	for (const auto& primitive : preparedScene.primitives)
	{
		topologyHash = Hash::ContinueFnv1a64Value(topologyHash, primitive.Object.GetValue());
	}
	topologyHash = Hash::FinalizeFnv1a64(topologyHash);
	if (preparedScene.geometryRevision != m_geometryRevision || topologyHash != m_workTopologyHash || !m_topology.Vertices)
	{
		UpdateTopology(BuildRenderGpuRayTracingPayloads(preparedScene, m_meshes));
		m_geometryRevision = preparedScene.geometryRevision;
		m_workTopologyHash = topologyHash;
	}

	return RenderSceneGpuRayTracingBindings{
		.Vertices = RenderSceneGpuBufferBinding::FromBuffer(m_topology.Vertices),
		.SkinInfluences = RenderSceneGpuBufferBinding::FromBuffer(m_topology.SkinInfluences),
		.Indices = RenderSceneGpuBufferBinding::FromBuffer(m_topology.Indices),
		.Instances = RenderSceneGpuBufferBinding::FromBuffer(m_topology.Instances),
		.bHasHitInstances = !preparedScene.primitives.empty()
	};
}

void RenderGpuRayTracing::UpdateTopology(const RenderGpuRayTracingPayloads& payloads)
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

void RenderGpuRayTracing::Reset() noexcept
{
	m_topology = {};
	m_geometryRevision = (std::numeric_limits<std::uint64_t>::max)();
	m_workTopologyHash = (std::numeric_limits<std::uint64_t>::max)();
}
