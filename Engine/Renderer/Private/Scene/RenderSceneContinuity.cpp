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
	const auto range = std::ranges::lower_bound(m_previousJointMatrixRanges, primitiveId, {}, &RenderJointMatrixRange::Object);
	if (range == m_previousJointMatrixRanges.end() || range->Object != primitiveId)
	{
		return {};
	}
	return std::span(m_previousJointMatrices).subspan(range->JointMatrixOffset, range->JointMatrixCount);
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
	m_previousJointMatrices = deformation.JointMatrices;
	m_previousJointMatrixRanges.clear();
	m_previousJointMatrixRanges.reserve(deformation.JointMatrixCopyRanges.size());
	for (const RenderJointMatrixCopyRange& range : deformation.JointMatrixCopyRanges)
	{
		m_previousJointMatrixRanges.push_back({range.Object, range.OutputOffset, static_cast<std::uint32_t>(range.Current.size())});
	}
}

void RenderScene::ResetContinuity() noexcept
{
	m_previousWorldTransforms.clear();
	m_previousJointMatrixRanges.clear();
	m_previousJointMatrices.clear();
}
