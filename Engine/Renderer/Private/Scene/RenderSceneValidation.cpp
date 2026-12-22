#include "Scene/RenderScene.h"

bool RenderScene::AdmitOrderedObject(RenderObjectId object, const RenderSceneDelta& delta, std::uint32_t& nextObjectIndex) const noexcept
{
	const auto index = object.GetValue();
	if (!object.IsValid() || index < nextObjectIndex)
	{
		return false;
	}
	nextObjectIndex = index + 1;
	if (!delta.bResetScene)
	{
		return Find(object) != nullptr;
	}
	return index < delta.Creates.size() && delta.Creates[index].Object == object;
}

bool RenderScene::ValidateDynamic(const RenderSceneDynamicData& dynamic, const RenderSceneDelta& delta) const
{
	std::uint32_t nextObjectIndex = 0;
	for (const RenderObjectDynamicData& primitive : dynamic.Objects)
	{
		if (!AdmitOrderedObject(primitive.Object, delta, nextObjectIndex))
		{
			return false;
		}
	}

	if (!delta.bResetScene)
	{
		return dynamic.JointMatrices.size() == m_jointMatrices.size();
	}

	if (dynamic.Objects.size() != delta.Creates.size())
	{
		return false;
	}

	nextObjectIndex = 0;
	for (const RenderJointMatrixRange& range : delta.JointMatrixRanges)
	{
		const auto end = std::uint64_t{range.JointMatrixOffset} + range.JointMatrixCount;
		const bool bValidObject = AdmitOrderedObject(range.Object, delta, nextObjectIndex);
		if (!bValidObject || end > dynamic.JointMatrices.size())
		{
			return false;
		}
	}

	return true;
}

bool RenderScene::ValidateDelta(const RenderSceneDelta& delta) const
{
	const bool bValidIdentity = delta.SceneGeneration != 0 && delta.SequenceNumber != 0;
	const bool bReplacesScene = delta.SceneGeneration > m_sceneGeneration;
	const bool bCurrentOrNewScene = delta.SceneGeneration >= m_sceneGeneration;
	if (!bValidIdentity || !bCurrentOrNewScene || delta.bResetScene != bReplacesScene)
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
		return delta.Materials.has_value() && delta.MaterialUpdates.empty();
	}

	const bool bHasSceneResources = delta.Materials || !delta.InstanceGroups.empty();
	const bool bHasLayout = !delta.JointMatrixRanges.empty() || !delta.Creates.empty();
	const bool bSequenceSkipped = m_sequenceNumber != 0 && delta.SequenceNumber != m_sequenceNumber + 1;
	if (bHasSceneResources || bHasLayout || bSequenceSkipped)
	{
		return false;
	}
	std::uint32_t nextObjectIndex = 0;
	for (const RenderMaterialUpdate& update : delta.MaterialUpdates)
	{
		if (!AdmitOrderedObject(update.Object, delta, nextObjectIndex))
		{
			return false;
		}
	}
	return true;
}
