#include "Scene/RenderScene.h"

#include "Scene/Preparation/Deformation/RenderDeformationPreparation.h"
#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"

#include <algorithm>

DirectX::XMFLOAT4X4 RenderScene::ResolvePreviousWorldMatrix(const RenderPrimitive& primitive) const noexcept
{
	const std::uint32_t slot = primitive.Object.GetValue();
	if (slot < m_previousWorldTransforms.size())
	{
		const PreviousWorldTransform& previous = m_previousWorldTransforms[slot];
		if (previous.Object == primitive.Object)
		{
			return previous.WorldMatrix;
		}
	}
	return primitive.Dynamic.WorldMatrix;
}

std::span<const DirectX::XMFLOAT4X4> RenderScene::FindPreviousJointMatrices(RenderObjectId primitiveId) const noexcept
{
	const auto history = m_jointMatrixHistory.find(primitiveId);
	return history != m_jointMatrixHistory.end() ? std::span<const DirectX::XMFLOAT4X4>{history->second} : std::span<const DirectX::XMFLOAT4X4>{};
}

void RenderScene::CommitContinuity(std::span<const PreparedRenderPrimitive> primitives, const RenderDeformationWork& deformation)
{
	CommitPreviousWorldTransforms(primitives);
	CommitJointMatrixContinuity(deformation);
}

void RenderScene::CommitPreviousWorldTransforms(std::span<const PreparedRenderPrimitive> primitives)
{
	m_previousWorldTransforms.clear();

	std::uint32_t requiredSlotCount = 0u;
	for (const PreparedRenderPrimitive& primitive : primitives)
	{
		requiredSlotCount = (std::max)(requiredSlotCount, primitive.Draw.Source.GpuSceneSlot + 1u);
	}
	m_previousWorldTransforms.resize(requiredSlotCount);

	for (const PreparedRenderPrimitive& primitive : primitives)
	{
		if (primitive.Object.IsValid())
		{
			m_previousWorldTransforms[primitive.Draw.Source.GpuSceneSlot] = PreviousWorldTransform{.Object = primitive.Object, .WorldMatrix = primitive.Draw.Transform.WorldMatrix};
		}
	}
}

void RenderScene::CommitJointMatrixContinuity(const RenderDeformationWork& deformation)
{
	std::size_t jointRangeIndex = 0u;
	for (auto history = m_jointMatrixHistory.begin(); history != m_jointMatrixHistory.end();)
	{
		while (jointRangeIndex < deformation.JointMatrixCopyRanges.size() && deformation.JointMatrixCopyRanges[jointRangeIndex].Object < history->first)
		{
			++jointRangeIndex;
		}
		const bool bJointHistoryUnavailable = jointRangeIndex >= deformation.JointMatrixCopyRanges.size() || deformation.JointMatrixCopyRanges[jointRangeIndex].Object != history->first;

		if (bJointHistoryUnavailable)
		{
			history = m_jointMatrixHistory.erase(history);
		}
		else
		{
			++history;
		}
	}

	for (const RenderJointMatrixCopyRange& range : deformation.JointMatrixCopyRanges)
	{
		const std::size_t begin = range.OutputOffset;
		const std::size_t end = begin + range.Current.size();
		if (end <= deformation.JointMatrices.size())
		{
			std::vector<DirectX::XMFLOAT4X4>& history = m_jointMatrixHistory[range.Object];
			history.assign(deformation.JointMatrices.begin() + begin, deformation.JointMatrices.begin() + end);
		}
	}
}

void RenderScene::ResetContinuity() noexcept
{
	m_previousWorldTransforms.clear();
	m_jointMatrixHistory.clear();
}
