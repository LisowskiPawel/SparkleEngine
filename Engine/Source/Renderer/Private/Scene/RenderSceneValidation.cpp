// Decides whether a submitted scene update may be applied to the render thread's scene.

#include "Scene/RenderScene.h"

const RenderPrimitive* RenderScene::Find(RenderObjectId object) const noexcept
{
	const std::size_t index = object.GetValue();
	const bool bFound = index < m_primitives.size() && m_primitives[index].Object == object;
	return bFound ? &m_primitives[index] : nullptr;
}

bool RenderScene::AdmitOrderedObject(RenderObjectId object, const RenderSceneDelta& delta, std::uint32_t& nextObjectIndex) const noexcept
{
	const std::uint32_t index = object.GetValue();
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
		const std::uint64_t end = std::uint64_t{range.JointMatrixOffset} + range.JointMatrixCount;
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
	if (!delta.bResetScene)
	{
		return delta.Creates.empty() && delta.JointMatrixRanges.empty() && !delta.Materials.has_value();
	}

	const std::uint32_t generation = static_cast<std::uint32_t>(delta.SceneGeneration);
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
	return delta.Materials.has_value();
}
