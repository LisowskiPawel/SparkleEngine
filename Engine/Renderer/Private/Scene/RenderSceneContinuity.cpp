#include "Scene/RenderScene.h"

#include "Scene/Preparation/PreparedRenderScene.h"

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

std::span<const DirectX::XMFLOAT4X4> RenderScene::FindPreviousJointMatrices(const RenderJointMatrixRange& range) const noexcept
{
	const auto slot = range.Object.GetValue();
	const bool bWasPrepared = slot < m_previousWorldTransforms.size() && m_previousWorldTransforms[slot].Object == range.Object;
	if (!bWasPrepared)
	{
		return {};
	}

	// Joint ranges stay fixed for a scene generation. Repeated preparation uses the current pose as history.
	const auto& history = m_bCurrentPalettesPrepared ? m_jointMatrices : m_previousJointMatrices;
	return std::span(history).subspan(range.JointMatrixOffset, range.JointMatrixCount);
}

void RenderScene::CommitContinuity(const PreparedRenderScene& preparedScene)
{
	CommitPreviousWorldTransforms(preparedScene.primitives);
	m_bCurrentPalettesPrepared = true;
}

void RenderScene::CommitPreviousWorldTransforms(std::span<const PreparedRenderPrimitive> primitives)
{
	m_previousWorldTransforms.clear();

	std::uint32_t requiredSlotCount = 0u;
	for (const PreparedRenderPrimitive& primitive : primitives)
	{
		requiredSlotCount = (std::max)(requiredSlotCount, primitive.Object.GetValue() + 1u);
	}
	m_previousWorldTransforms.resize(requiredSlotCount);

	for (const PreparedRenderPrimitive& primitive : primitives)
	{
		if (primitive.Object.IsValid())
		{
			m_previousWorldTransforms[primitive.Object.GetValue()] = PreviousWorldTransform{.Object = primitive.Object, .WorldMatrix = primitive.Draw.Transform.WorldMatrix};
		}
	}
}

void RenderScene::ResetContinuity() noexcept
{
	m_previousWorldTransforms.clear();
	m_bCurrentPalettesPrepared = false;
	m_previousJointMatrices.clear();
}
