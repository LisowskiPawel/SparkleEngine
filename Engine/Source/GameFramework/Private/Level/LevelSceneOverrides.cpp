// Keeps what a level stores about its scene objects consistent with the scene asset.

#include "Level/LevelSceneOverrides.h"

#include "Assets/Public/Level/LevelDesc.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>

static const SceneInstanceDesc& ResolveSourceObject(const SceneDesc& scene, const LevelObjectOverride& object)
{
	const bool bSourceRecordAtOrAboveLimit = object.SourceRecord >= scene.Instances.size();
	if (bSourceRecordAtOrAboveLimit)
	{
		throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
	}

	const SceneInstanceDesc& instance = scene.Instances[object.SourceRecord];
	const SceneMeshReference& mesh = scene.MeshAssetReferences[instance.MeshAssetIndex];
	const bool bSourceMatches = object.SourceInstance == instance.SourceInstanceId && object.SourceNode == instance.SourceNodeIndex;
	const bool bMeshMismatch = !bSourceMatches || object.MeshAssetId != mesh.MeshAssetId;
	if (bMeshMismatch)
	{
		throw Diagnostics::Error("Saved scene object does not match its cooked source or mesh.");
	}

	return instance;
}

static MaterialHandle ResolveSavedMaterial(const SceneDesc& scene, Assets::AssetId material)
{
	const bool bIsInvalidAssetId = material == Assets::InvalidAssetId;
	if (bIsInvalidAssetId)
	{
		return {};
	}

	const auto found = std::ranges::find(scene.MaterialAssetReferences, material);
	const bool bMissingFound = found == scene.MaterialAssetReferences.end();
	if (bMissingFound)
	{
		throw Diagnostics::Error("Saved material is unavailable in the cooked scene.");
	}

	auto savedMaterial = MaterialHandle(static_cast<std::uint32_t>(found - scene.MaterialAssetReferences.begin()));
	return savedMaterial;
}

MaterialHandle ResolveSceneObjectMaterial(const SceneDesc& scene, const LevelObjectOverride& object)
{
	ResolveSourceObject(scene, object);
	auto sceneObjectMaterial = ResolveSavedMaterial(scene, object.Material);
	return sceneObjectMaterial;
}

static bool SameVector(const DirectX::XMFLOAT3& left, const DirectX::XMFLOAT3& right) noexcept
{
	const DirectX::XMVECTOR epsilon = DirectX::XMVectorReplicate(0.000001f);
	const auto leftVector = DirectX::XMLoadFloat3(&left);
	const auto rightVector = DirectX::XMLoadFloat3(&right);
	const bool bSameVector = DirectX::XMVector3NearEqual(leftVector, rightVector, epsilon);
	return bSameVector;
}

void KeepChangedSceneObjects(LevelDesc& level, const SceneDesc& scene)
{
	std::erase_if(
		level.Objects,
		[&](const LevelObjectOverride& object)
		{
			const SceneInstanceDesc& instance = ResolveSourceObject(scene, object);
			const MaterialHandle material = ResolveSavedMaterial(scene, object.Material);
			const bool bSkipInstance = !object.bVisible || material.GetIndex() != instance.MaterialAssetIndex;
			if (bSkipInstance)
			{
				return false;
			}

			const Transform baked(DirectX::XMLoadFloat4x4(&instance.WorldTransform));
			const Transform& local = object.LocalTransform;
			const auto translation = local.GetTranslation();
			const auto bakedTranslation = baked.GetTranslation();
			const bool bSameVector = SameVector(translation, bakedTranslation);
			if (!bSameVector)
			{
				return false;
			}

			const auto rotation = local.GetRotationEuler();
			const auto bakedRotation = baked.GetRotationEuler();
			const bool bIsSameVector = SameVector(rotation, bakedRotation);
			if (!bIsSameVector)
			{
				return false;
			}

			const auto scale = local.GetScale();
			const auto bakedScale = baked.GetScale();
			const bool bMatches = SameVector(scale, bakedScale);
			return bMatches;
		});
	std::ranges::sort(level.Objects, {}, &LevelObjectOverride::SourceRecord);
}
