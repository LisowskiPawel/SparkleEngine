#include "PCH.h"
#include "Scene/RenderScene.h"

#include <algorithm>

bool RenderScene::ValidateDynamic(const RenderSceneDynamicData& dynamic, const RenderSceneDelta& delta) const
{
	const bool bObjectsOrdered = std::ranges::adjacent_find(dynamic.Objects, std::ranges::greater_equal{}, &RenderObjectDynamicData::Object) == dynamic.Objects.end();
	const auto unorderedRange = std::ranges::adjacent_find(dynamic.JointMatrixRanges, std::ranges::greater_equal{}, &RenderJointMatrixRange::Object);
	if (!bObjectsOrdered || unorderedRange != dynamic.JointMatrixRanges.end())
	{
		return false;
	}

	for (const RenderObjectDynamicData& primitive : dynamic.Objects)
	{
		if (!primitive.Object.IsValid() || !IsObjectAvailable(primitive.Object, delta))
		{
			return false;
		}
	}

	if (delta.bResetScene && dynamic.Objects.size() != delta.Creates.size())
	{
		return false;
	}

	for (const RenderJointMatrixRange& range : dynamic.JointMatrixRanges)
	{
		const bool bInvalidMatrixRangeObject = !range.Object.IsValid() || !IsObjectAvailable(range.Object, delta);
		const bool bInvalidMatrixRangeJointMatrices = bInvalidMatrixRangeObject || (range.JointMatrixOffset > dynamic.JointMatrices.size());
		const bool bInvalidJointMatrixRange = bInvalidMatrixRangeJointMatrices || (range.JointMatrixCount > dynamic.JointMatrices.size() - range.JointMatrixOffset);

		if (bInvalidJointMatrixRange)
		{
			return false;
		}
	}

	return true;
}

bool RenderScene::ValidateDelta(const RenderSceneDelta& delta) const
{
	if (delta.SceneGeneration == 0 || delta.SequenceNumber == 0)
	{
		return false;
	}
	if (delta.SceneGeneration < m_sceneGeneration)
	{
		return false;
	}
	if (delta.SceneGeneration == m_sceneGeneration && delta.SequenceNumber == m_sequenceNumber)
	{
		return false;
	}
	if (delta.SceneGeneration == m_sceneGeneration && m_sequenceNumber != 0 && delta.SequenceNumber != m_sequenceNumber + 1)
	{
		return false;
	}
	if (delta.bResetScene != (delta.SceneGeneration > m_sceneGeneration))
	{
		return false;
	}
	if (delta.bResetScene)
	{
		const auto generation = static_cast<std::uint32_t>(delta.SceneGeneration);
		for (std::size_t index = 0; index < delta.Creates.size(); ++index)
		{
			const RenderObjectCreate& create = delta.Creates[index];
			const bool bDenseIdentity = create.Object.GetValue() == index && create.Object.GetGeneration() == generation;
			const bool bCurrentMesh = create.Static.Mesh.IsValid() && create.Static.Mesh.GetGeneration() == generation;
			if (!bDenseIdentity || !bCurrentMesh)
			{
				return false;
			}
		}
		return delta.MaterialUpdates.empty();
	}

	const bool bHasSceneResources = delta.Materials || !delta.InstanceGroups.empty();
	if (bHasSceneResources || !delta.Creates.empty())
	{
		return false;
	}
	const auto unordered = std::ranges::adjacent_find(delta.MaterialUpdates, std::ranges::greater_equal{}, &RenderMaterialUpdate::Object);
	return unordered == delta.MaterialUpdates.end() && std::ranges::all_of(delta.MaterialUpdates, [this](const auto& update) { return Find(update.Object) != nullptr; });
}
