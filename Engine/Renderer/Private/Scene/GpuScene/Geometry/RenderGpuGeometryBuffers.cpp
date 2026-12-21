#include "PCH.h"
#include "Scene/GpuScene/Geometry/RenderGpuGeometryBuffers.h"

#include "Core/Public/Math/MathUtils.h"
#include "Scene/GpuScene/Geometry/RenderGpuGeometryState.h"
#include "Scene/Preparation/PreparedRenderScene.h"

RenderGpuGeometryBuffers::RenderGpuGeometryBuffers(RhiResourceService& resources) noexcept :
    m_resourceService(resources)
{
}

RenderSceneGpuGeometryBindings RenderGpuGeometryBuffers::Update(const RenderGpuGeometryState& geometry, const PreparedRenderScene& preparedScene, std::uint32_t frameIndex)
{
	FrameStorage& storage = m_frames[frameIndex % m_frames.size()];
	const RenderGpuGeometryPayloads& payloads = geometry.GetPayloads();
	geometry.CollectMeshInstanceWriteRanges(storage.MeshInstanceRevision, m_writeRanges);

	storage.MeshInstances.UpdateRanges(
	    m_resourceService,
	    std::as_bytes(std::span<const MeshInstanceData>{payloads.MeshInstances}),
	    static_cast<std::uint32_t>(sizeof(MeshInstanceData)),
	    m_writeRanges,
	    L"MeshInstances");

	storage.MeshInstanceRevision = geometry.GetMeshInstanceRevision();

	if (storage.MeshInstanceSlotRevision != geometry.GetMeshInstanceSlotRevision())
	{
		storage.MeshInstanceSlots.Update(m_resourceService, std::span{payloads.MeshInstanceSlots}, L"MeshInstanceSlots");
		storage.MeshInstanceSlotRevision = geometry.GetMeshInstanceSlotRevision();
	}

	static_assert(sizeof(DirectX::XMFLOAT4X4) == sizeof(JointMatrixData));
	static const DirectX::XMFLOAT4X4 identity = MathUtils::IdentityFloat4x4();
	const auto current = std::span(preparedScene.jointMatrices);
	const auto previous = std::span(preparedScene.previousJointMatrices);
	const auto currentPayload = current.empty() ? std::span<const DirectX::XMFLOAT4X4>(&identity, 1) : current;
	const bool bHasPrevious = !current.empty() && previous.size() == current.size();
	const auto previousPayload = bHasPrevious ? previous : currentPayload;
	storage.JointMatrices.Update(m_resourceService, currentPayload, L"SkinningJointMatrices");
	storage.PreviousJointMatrices.Update(m_resourceService, previousPayload, L"PreviousSkinningJointMatrices");

	return RenderSceneGpuGeometryBindings{
	    .MeshInstances = storage.MeshInstances.GetBinding(),
	    .MeshInstanceSlots = storage.MeshInstanceSlots.GetBinding(),
	    .JointMatrices = storage.JointMatrices.GetBinding(),
	    .PreviousJointMatrices = storage.PreviousJointMatrices.GetBinding()};
}

void RenderGpuGeometryBuffers::Reset() noexcept
{
	for (FrameStorage& storage : m_frames)
	{
		storage.MeshInstances.Reset();
		storage.MeshInstanceSlots.Reset();
		storage.JointMatrices.Reset();
		storage.PreviousJointMatrices.Reset();
		storage.MeshInstanceRevision = 0u;
		storage.MeshInstanceSlotRevision = 0u;
	}
}
