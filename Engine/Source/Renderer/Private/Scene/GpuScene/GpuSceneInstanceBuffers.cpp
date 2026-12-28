// The frame's mesh instances and their joint matrices as the per-frame GPU tables draws and hits read.

#include "Scene/GpuScene/GpuSceneInstanceBuffers.h"

#include "Core/Public/Math/MathUtils.h"
#include "Scene/Frame/RenderSceneFrame.h"

GpuSceneInstanceBuffers::GpuSceneInstanceBuffers(RhiResourceService& resources) noexcept :
	m_resources(resources)
{
}

static MeshInstanceData BuildMeshInstanceRow(const MeshInstance& instance) noexcept
{
	const DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&instance.WorldMatrix);
	const DirectX::XMMATRIX inverseWorld = DirectX::XMMatrixInverse(nullptr, world);
	DirectX::XMFLOAT4X4 worldInverseMatrix;
	DirectX::XMStoreFloat4x4(&worldInverseMatrix, inverseWorld);

	const bool bSkinned = instance.MeshKind == SceneMeshKind::Skeletal && instance.JointMatrixOffset != kInvalidMeshInstanceJointMatrixOffset;
	const std::uint32_t skinnedFlag = bSkinned ? MeshInstanceFlag_Skinned : 0u;
	const std::uint32_t mirroredFlag = instance.bMirrored ? MeshInstanceFlag_Mirrored : 0u;
	MeshInstanceData meshInstanceRow = {
		.WorldMatrix = instance.WorldMatrix,
		.PreviousWorldMatrix = instance.PreviousWorldMatrix,
		.WorldInverseMatrix = worldInverseMatrix,
		.MaterialSlot = instance.MaterialSlot,
		.Flags = skinnedFlag | mirroredFlag,
		.JointMatrixOffset = instance.JointMatrixOffset,
		.GpuSceneSlot = instance.Object.GetValue()};
	return meshInstanceRow;
}

void GpuSceneInstanceBuffers::WriteMeshInstanceRows(std::span<const MeshInstance> meshInstances)
{
	// Mesh instances are ordered by object slot, and an empty scene still binds one row.
	const std::size_t requiredRowCount = meshInstances.empty() ? 1u : static_cast<std::size_t>(meshInstances.back().Object.GetValue()) + 1u;
	const bool bRequiredRowCountAboveLimit = requiredRowCount > m_meshInstanceRows.size();
	if (bRequiredRowCountAboveLimit)
	{
		m_meshInstanceRows.resize(requiredRowCount);
	}

	for (const MeshInstance& instance : meshInstances)
	{
		m_meshInstanceRows[instance.Object.GetValue()] = BuildMeshInstanceRow(instance);
	}
}

GpuSceneInstanceBufferViews GpuSceneInstanceBuffers::Update(const RenderSceneFrame& frame, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
{
	WriteMeshInstanceRows(frame.MeshInstances);

	// A frame without skinned meshes still binds one identity joint matrix.
	static_assert(sizeof(DirectX::XMFLOAT4X4) == sizeof(JointMatrixData));
	static const DirectX::XMFLOAT4X4 identity = MathUtils::IdentityFloat4x4();
	const std::span<const DirectX::XMFLOAT4X4> identityPalette(&identity, 1u);
	const bool bHasJointMatrices = !frame.JointMatrices.empty();
	const std::span<const DirectX::XMFLOAT4X4> jointMatrices = bHasJointMatrices ? std::span(frame.JointMatrices) : identityPalette;
	const std::span<const DirectX::XMFLOAT4X4> previousJointMatrices = bHasJointMatrices ? std::span(frame.PreviousJointMatrices) : identityPalette;

	FrameBuffers& buffers = m_frames[frameIndex % m_frames.size()];
	buffers.MeshInstances.Update(m_resources, std::as_bytes(std::span(m_meshInstanceRows)), sizeof(MeshInstanceData), L"MeshInstances");
	buffers.MeshInstanceSlots.Update(m_resources, std::as_bytes(rasterInstanceSlots), sizeof(std::uint32_t), L"MeshInstanceSlots");
	buffers.JointMatrices.Update(m_resources, std::as_bytes(jointMatrices), sizeof(JointMatrixData), L"SkinningJointMatrices");
	buffers.PreviousJointMatrices.Update(m_resources, std::as_bytes(previousJointMatrices), sizeof(JointMatrixData), L"PreviousSkinningJointMatrices");

	GpuSceneInstanceBufferViews update = {
		.MeshInstances = buffers.MeshInstances.GetView(),
		.MeshInstanceSlots = buffers.MeshInstanceSlots.GetView(),
		.JointMatrices = buffers.JointMatrices.GetView(),
		.PreviousJointMatrices = buffers.PreviousJointMatrices.GetView()};
	return update;
}
