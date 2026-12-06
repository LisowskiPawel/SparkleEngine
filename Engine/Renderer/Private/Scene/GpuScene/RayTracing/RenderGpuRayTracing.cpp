#include "PCH.h"
#include "Scene/GpuScene/RayTracing/RenderGpuRayTracing.h"

#include "Core/Public/Hash/HashUtils.h"
#include "Scene/Preparation/PreparedRenderScene.h"

RenderGpuRayTracing::RenderGpuRayTracing(RhiResourceService& resources, const GpuMeshCache& meshes) noexcept :
    m_resourceService(resources),
    m_meshes(meshes)
{
}

RenderSceneGpuRayTracingBindings RenderGpuRayTracing::Update(const PreparedRenderScene& preparedScene, std::uint32_t frameIndex)
{
	FrameStorage& storage = m_frames[frameIndex % m_frames.size()];
	RefreshPayloads(preparedScene);
	UploadFrame(storage);
	return BuildBindings(storage);
}

void RenderGpuRayTracing::RefreshPayloads(const PreparedRenderScene& preparedScene)
{
	std::uint64_t topologyHash = Hash::ContinueFnv1a64Value(Hash::kFnv64OffsetBasis, preparedScene.rayTracingInstances.size());
	for (const RenderRayTracingInstance& input : preparedScene.rayTracingInstances)
	{
		topologyHash = Hash::ContinueFnv1a64Value(topologyHash, input.GpuSceneSlot);
	}
	topologyHash = Hash::FinalizeFnv1a64(topologyHash);
	const bool bTopologyChanged = preparedScene.structuralRevision != m_structuralRevision || topologyHash != m_workTopologyHash;
	const bool bPayloadChanged = bTopologyChanged || preparedScene.materialRevision != m_materialRevision;
	if (bPayloadChanged)
	{
		BuildRenderGpuRayTracingPayloads(preparedScene, m_meshes, m_payloads);
		const bool bRebuildRequiredInstanceCount = bTopologyChanged || m_payloads.InstanceCount == 0u;
		const bool bTopologyRebuildRequired = bRebuildRequiredInstanceCount || (!m_topology.Vertices.GetBinding());

		if (bTopologyRebuildRequired)
		{
			UpdateTopology();
		}

		m_structuralRevision = preparedScene.structuralRevision;
		m_workTopologyHash = topologyHash;
		m_materialRevision = preparedScene.materialRevision;
		++m_payloadRevision;
	}
}

void RenderGpuRayTracing::UploadFrame(FrameStorage& storage)
{
	if (storage.PayloadRevision != m_payloadRevision)
	{
		storage.RayTracingInstances.Update(m_resourceService, std::span{m_payloads.Instances}, L"RayTracingHitInstances");
		storage.PayloadRevision = m_payloadRevision;
	}
}

RenderSceneGpuRayTracingBindings RenderGpuRayTracing::BuildBindings(const FrameStorage& storage) const noexcept
{
	return RenderSceneGpuRayTracingBindings{
	    .Vertices = m_topology.Vertices.GetBinding(),
	    .SkinInfluences = m_topology.SkinInfluences.GetBinding(),
	    .Indices = m_topology.Indices.GetBinding(),
	    .Instances = storage.RayTracingInstances.GetBinding(),
	    .InstanceCount = m_payloads.InstanceCount};
}

void RenderGpuRayTracing::UpdateTopology()
{
	m_topology.Vertices.Replace(m_resourceService, std::span{m_payloads.Vertices}, L"RayTracingHitVertices");
	m_topology.SkinInfluences.Replace(m_resourceService, std::span{m_payloads.SkinInfluences}, L"RayTracingHitSkinInfluences");
	m_topology.Indices.Replace(m_resourceService, std::span{m_payloads.Indices}, L"RayTracingHitIndices");
}

void RenderGpuRayTracing::Reset() noexcept
{
	for (FrameStorage& storage : m_frames)
	{
		storage.RayTracingInstances.Reset();
		storage.PayloadRevision = 0u;
	}
	m_topology.Vertices.Reset();
	m_topology.SkinInfluences.Reset();
	m_topology.Indices.Reset();
	m_payloads = {};
	m_payloadRevision = 0u;
	m_structuralRevision = (std::numeric_limits<std::uint64_t>::max)();
	m_workTopologyHash = (std::numeric_limits<std::uint64_t>::max)();
	m_materialRevision = (std::numeric_limits<std::uint64_t>::max)();
}
