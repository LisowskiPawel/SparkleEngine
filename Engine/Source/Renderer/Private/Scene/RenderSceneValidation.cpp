// Decides whether a submitted scene update may be applied to the render thread's scene.

#include "Scene/RenderScene.h"

const RenderPrimitive* RenderScene::Find(RenderObjectId object) const noexcept
{
	const std::size_t index = object.GetValue();
	const bool bFound = index < m_primitives.size() && m_primitives[index].Object == object;
	const auto renderPrimitive = bFound ? &m_primitives[index] : nullptr;
	return renderPrimitive;
}

bool RenderScene::AdmitOrderedObject(RenderObjectId object, const RenderSceneDelta& delta, std::uint32_t& nextObjectIndex) const noexcept
{
	const std::uint32_t index = object.GetValue();
	const bool bInvalidObject = !object.IsValid() || index < nextObjectIndex;
	if (bInvalidObject)
	{
		return false;
	}

	nextObjectIndex = index + 1;
	if (!delta.bResetScene)
	{
		const bool bAdmitOrderedObject = Find(object) != nullptr;
		return bAdmitOrderedObject;
	}

	const bool bIsAdmitOrderedObject = index < delta.Creates.size() && delta.Creates[index].Object == object;
	return bIsAdmitOrderedObject;
}

bool RenderScene::ValidateDynamic(const RenderSceneDynamicData& dynamic, const RenderSceneDelta& delta) const
{
	std::uint32_t nextObjectIndex = 0;
	for (const RenderObjectDynamicData& primitive : dynamic.Objects)
	{
		const bool bAdmitOrderedObject = AdmitOrderedObject(primitive.Object, delta, nextObjectIndex);
		if (!bAdmitOrderedObject)
		{
			return false;
		}
	}

	if (!delta.bResetScene)
	{
		const bool bDynamic = dynamic.JointMatrices.size() == m_jointMatrices.size();
		return bDynamic;
	}

	const bool bObjectsSizeDiffers = dynamic.Objects.size() != delta.Creates.size();
	if (bObjectsSizeDiffers)
	{
		return false;
	}

	nextObjectIndex = 0;
	for (const RenderJointMatrixRange& range : delta.JointMatrixRanges)
	{
		const std::uint64_t end = std::uint64_t{range.JointMatrixOffset} + range.JointMatrixCount;
		const bool bValidObject = AdmitOrderedObject(range.Object, delta, nextObjectIndex);
		const bool bInvalidJointRange = !bValidObject || end > dynamic.JointMatrices.size();
		if (bInvalidJointRange)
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
		const bool bNoGeometryChanges = delta.Creates.empty() && delta.JointMatrixRanges.empty();
		const bool bDelta = bNoGeometryChanges && !delta.Materials.has_value();
		return bDelta;
	}

	const std::uint32_t generation = static_cast<std::uint32_t>(delta.SceneGeneration);
	for (std::size_t index = 0; index < delta.Creates.size(); ++index)
	{
		const RenderObjectCreate& create = delta.Creates[index];
		const bool bDenseIdentity = create.Object.GetValue() == index && create.Object.GetGeneration() == generation;
		const bool bCurrentMesh = create.Static.Mesh.IsValid() && create.Static.Mesh.GetGeneration() == generation;
		const bool bInvalidIdentity = !bDenseIdentity || !bCurrentMesh;
		if (bInvalidIdentity)
		{
			return false;
		}
	}

	const bool bIsDelta = delta.Materials.has_value();
	return bIsDelta;
}
