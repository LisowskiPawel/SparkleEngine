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

	for (const RenderObjectCreate& create : delta.Creates)
	{
		const auto dynamicObject = std::lower_bound(
		    dynamic.Objects.begin(),
		    dynamic.Objects.end(),
		    create.Object,
		    [](const RenderObjectDynamicData& primitive, RenderObjectId identity) { return primitive.Object < identity; });

		const bool bHasDynamicData = dynamicObject != dynamic.Objects.end() && dynamicObject->Object == create.Object;
		if (!bHasDynamicData)
		{
			return false;
		}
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
	if (delta.SceneGeneration > m_sceneGeneration && !delta.bResetScene)
	{
		return false;
	}
	if (delta.bResetScene)
	{
		const auto unordered = std::ranges::adjacent_find(delta.Creates, std::ranges::greater_equal{}, &RenderObjectCreate::Object);
		const bool bValidCreateOrder = unordered == delta.Creates.end() && delta.MaterialUpdates.empty();
		return bValidCreateOrder && std::ranges::all_of(delta.Creates, [](const auto& create) { return create.Object.IsValid() && create.Static.Mesh.IsValid(); });
	}

	const bool bHasSceneResources = delta.Materials || !delta.InstanceGroups.empty();
	if (bHasSceneResources || !delta.Creates.empty())
	{
		return false;
	}
	const auto unordered = std::ranges::adjacent_find(delta.MaterialUpdates, std::ranges::greater_equal{}, &RenderMaterialUpdate::Object);
	return unordered == delta.MaterialUpdates.end() && std::ranges::all_of(delta.MaterialUpdates, [this](const auto& update) { return Find(update.Object) != nullptr; });
}
