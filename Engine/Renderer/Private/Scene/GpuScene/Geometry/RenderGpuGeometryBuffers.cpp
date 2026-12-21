#include "PCH.h"
#include "Scene/GpuScene/Geometry/RenderGpuGeometryBuffers.h"

#include "Core/Public/Math/MathUtils.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <algorithm>
#include <cstring>

RenderGpuGeometryBuffers::RenderGpuGeometryBuffers(RhiResourceService& resources) noexcept :
    m_resourceService(resources)
{
}

static MeshInstanceData BuildMeshInstance(const PreparedRenderPrimitive& primitive) noexcept
{
	const MeshDraw& draw = primitive.Draw;
	const DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&draw.Transform.WorldMatrix);
	const DirectX::XMMATRIX inverseWorld = DirectX::XMMatrixInverse(nullptr, world);
	DirectX::XMFLOAT4X4 worldInverse;
	DirectX::XMStoreFloat4x4(&worldInverse, inverseWorld);

	const bool bSkinned = draw.Geometry.MeshKind == SceneMeshKind::Skeletal && draw.Skinning.JointMatrixOffset != kInvalidMeshInstanceJointMatrixOffset;
	const std::uint32_t flags = bSkinned ? MeshInstanceFlag_Skinned : 0u;

	return MeshInstanceData{
		.WorldMatrix = draw.Transform.WorldMatrix,
		.PreviousWorldMatrix = draw.Transform.PreviousWorldMatrix,
		.WorldInverseMatrix = worldInverse,
		.MaterialSlot = draw.MaterialSlot,
		.Flags = flags,
		.JointMatrixOffset = draw.Skinning.JointMatrixOffset,
		.GpuSceneSlot = primitive.Object.GetValue()
	};
}

void RenderGpuGeometryBuffers::RefreshMeshInstances(const PreparedRenderScene& preparedScene)
{
	std::size_t requiredCapacity = 1u;
	for (const PreparedRenderPrimitive& primitive : preparedScene.primitives)
	{
		requiredCapacity = (std::max)(requiredCapacity, static_cast<std::size_t>(primitive.Object.GetValue()) + 1u);
	}

	bool bChanged = false;
	if (requiredCapacity > m_meshInstances.size())
	{
		m_meshInstances.resize(requiredCapacity);
		bChanged = true;
	}

	for (const PreparedRenderPrimitive& primitive : preparedScene.primitives)
	{
		const std::size_t slot = primitive.Object.GetValue();
		const MeshInstanceData value = BuildMeshInstance(primitive);
		if (std::memcmp(&m_meshInstances[slot], &value, sizeof(value)) == 0)
		{
			continue;
		}

		m_meshInstances[slot] = value;
		bChanged = true;
	}

	if (bChanged)
	{
		++m_meshInstanceRevision;
	}
}

RenderSceneGpuGeometryBindings RenderGpuGeometryBuffers::Update(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
{
	RefreshMeshInstances(preparedScene);
	FrameStorage& storage = m_frames[frameIndex % m_frames.size()];
	if (storage.MeshInstanceRevision != m_meshInstanceRevision)
	{
		storage.MeshInstances.Update(m_resourceService, std::span(m_meshInstances), L"MeshInstances");
		storage.MeshInstanceRevision = m_meshInstanceRevision;
	}

	storage.MeshInstanceSlots.Update(m_resourceService, rasterInstanceSlots, L"MeshInstanceSlots");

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
	m_meshInstances = std::vector<MeshInstanceData>{};
	m_meshInstanceRevision = 0u;
	for (FrameStorage& storage : m_frames)
	{
		storage.MeshInstances.Reset();
		storage.MeshInstanceSlots.Reset();
		storage.JointMatrices.Reset();
		storage.PreviousJointMatrices.Reset();
		storage.MeshInstanceRevision = 0u;
	}
}
