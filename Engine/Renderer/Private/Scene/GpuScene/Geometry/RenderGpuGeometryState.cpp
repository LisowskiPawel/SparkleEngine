#include "Scene/GpuScene/Geometry/RenderGpuGeometryState.h"

#include "Scene/Preparation/PreparedRenderScene.h"

#include <algorithm>
#include <cstring>

void RenderGpuGeometryState::CollectMeshInstanceWriteRanges(std::uint64_t appliedRevision, std::vector<StructuredBufferElementRange>& ranges) const
{
	ranges.clear();
	if (appliedRevision >= m_meshInstanceRevision)
	{
		return;
	}

	std::size_t index = 0u;
	while (index < m_meshInstanceElementRevisions.size())
	{
		if (m_meshInstanceElementRevisions[index] <= appliedRevision)
		{
			++index;
			continue;
		}

		const std::size_t firstElement = index;
		do
		{
			++index;
		} while (index < m_meshInstanceElementRevisions.size() && m_meshInstanceElementRevisions[index] > appliedRevision);

		ranges.push_back(StructuredBufferElementRange{.FirstElement = static_cast<std::uint32_t>(firstElement), .ElementCount = static_cast<std::uint32_t>(index - firstElement)});
	}
}

void RenderGpuGeometryState::Reset() noexcept
{
	m_meshInstances = std::vector<MeshInstanceData>{};
	m_meshInstanceElementRevisions.clear();
	m_meshInstanceRevision = 0u;
}

void RenderGpuGeometryState::Update(const PreparedRenderScene& preparedScene)
{
	std::size_t requiredCapacity = 1u;
	for (const PreparedRenderPrimitive& primitive : preparedScene.primitives)
	{
		requiredCapacity = (std::max)(requiredCapacity, static_cast<std::size_t>(primitive.Object.GetValue()) + 1u);
	}

	const std::uint64_t nextRevision = m_meshInstanceRevision + 1u;
	bool bChanged = false;
	if (requiredCapacity > m_meshInstances.size())
	{
		const std::size_t previousCapacity = m_meshInstances.size();
		m_meshInstances.resize(requiredCapacity);
		m_meshInstanceElementRevisions.resize(requiredCapacity);
		std::fill(m_meshInstanceElementRevisions.begin() + previousCapacity, m_meshInstanceElementRevisions.end(), nextRevision);
		bChanged = true;
	}

	for (const PreparedRenderPrimitive& primitive : preparedScene.primitives)
	{
		const std::size_t slot = primitive.Object.GetValue();
		const MeshInstanceData value = BuildMeshInstance(primitive);
		if (HasSameMeshInstance(m_meshInstances[slot], value))
		{
			continue;
		}

		m_meshInstances[slot] = value;
		m_meshInstanceElementRevisions[slot] = nextRevision;
		bChanged = true;
	}

	if (bChanged)
	{
		m_meshInstanceRevision = nextRevision;
	}
}

MeshInstanceData RenderGpuGeometryState::BuildMeshInstance(const PreparedRenderPrimitive& primitive) noexcept
{
	const MeshDraw& draw = primitive.Draw;
	const DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&draw.Transform.WorldMatrix);
	const DirectX::XMMATRIX inverseWorld = DirectX::XMMatrixInverse(nullptr, world);
	DirectX::XMFLOAT4X4 worldInverse;
	DirectX::XMStoreFloat4x4(&worldInverse, inverseWorld);
	const DirectX::XMMATRIX inverseTranspose = DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&worldInverse));
	DirectX::XMFLOAT3X4 worldInverseTranspose;
	DirectX::XMStoreFloat3x4(&worldInverseTranspose, inverseTranspose);

	const bool bSkinned = draw.Geometry.MeshKind == SceneMeshKind::Skeletal && draw.Skinning.JointMatrixOffset != kInvalidMeshInstanceJointMatrixOffset;
	const std::uint32_t flags = bSkinned ? MeshInstanceFlag_Skinned : 0u;

	return MeshInstanceData{
		.WorldMatrix = draw.Transform.WorldMatrix,
		.PreviousWorldMatrix = draw.Transform.PreviousWorldMatrix,
		.WorldInverseMatrix = worldInverse,
		.WorldInverseTranspose = worldInverseTranspose,
		.MaterialSlot = draw.MaterialSlot,
		.Flags = flags,
		.JointMatrixOffset = draw.Skinning.JointMatrixOffset,
		.GpuSceneSlot = primitive.Object.GetValue()
	};
}

bool RenderGpuGeometryState::HasSameMeshInstance(const MeshInstanceData& left, const MeshInstanceData& right) noexcept
{
	return std::memcmp(&left.WorldMatrix, &right.WorldMatrix, sizeof(left.WorldMatrix)) == 0
		&& std::memcmp(&left.PreviousWorldMatrix, &right.PreviousWorldMatrix, sizeof(left.PreviousWorldMatrix)) == 0
		&& std::memcmp(&left.WorldInverseMatrix, &right.WorldInverseMatrix, sizeof(left.WorldInverseMatrix)) == 0
		&& std::memcmp(&left.WorldInverseTranspose, &right.WorldInverseTranspose, sizeof(left.WorldInverseTranspose)) == 0 && left.MaterialSlot == right.MaterialSlot && left.Flags == right.Flags
		&& left.JointMatrixOffset == right.JointMatrixOffset && left.GpuSceneSlot == right.GpuSceneSlot;
}
