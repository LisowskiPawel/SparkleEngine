// Keeps what a level stores about its scene objects consistent with the scene asset.

#include "PCH.h"
#include "Level/LevelSceneOverrides.h"

#include "Assets/Public/Level/LevelDesc.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>

void ValidateSceneCamera(const LevelDesc& level, const SceneDesc& scene)
{
	if (level.sceneCamera && *level.sceneCamera >= scene.cameras.size())
	{
		throw Diagnostics::Error("Saved perspective camera is unavailable in the cooked scene.");
	}
}

static const SceneInstanceDesc& ResolveSourceObject(const SceneDesc& scene, const LevelObjectOverride& object)
{
	if (object.SourceRecord >= scene.instances.size())
	{
		throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
	}
	const auto& instance = scene.instances[object.SourceRecord];
	const auto& mesh = scene.meshAssetReferences[instance.meshAssetIndex];
	const bool bSourceMatches = object.SourceInstance == instance.sourceInstanceId && object.SourceNode == instance.sourceNodeIndex;
	if (!bSourceMatches || object.MeshAssetId != mesh.meshAssetId)
	{
		throw Diagnostics::Error("Saved scene object does not match its cooked source or mesh.");
	}
	return instance;
}

static MaterialHandle ResolveSavedMaterial(const SceneDesc& scene, Assets::AssetId material)
{
	if (material == Assets::InvalidAssetId)
	{
		return {};
	}
	const auto found = std::ranges::find(scene.materialAssetReferences, material);
	if (found == scene.materialAssetReferences.end())
	{
		throw Diagnostics::Error("Saved material is unavailable in the cooked scene.");
	}
	return MaterialHandle(static_cast<std::uint32_t>(found - scene.materialAssetReferences.begin()));
}

MaterialHandle ResolveSceneObjectMaterial(const SceneDesc& scene, const LevelObjectOverride& object)
{
	ResolveSourceObject(scene, object);
	return ResolveSavedMaterial(scene, object.Material);
}

static bool SameVector(const DirectX::XMFLOAT3& left, const DirectX::XMFLOAT3& right) noexcept
{
	const auto epsilon = DirectX::XMVectorReplicate(0.000001f);
	return DirectX::XMVector3NearEqual(DirectX::XMLoadFloat3(&left), DirectX::XMLoadFloat3(&right), epsilon);
}

void KeepChangedSceneObjects(LevelDesc& level, const SceneDesc& scene)
{
	std::erase_if(
	    level.objects,
	    [&](const LevelObjectOverride& object)
	    {
		    const auto& instance = ResolveSourceObject(scene, object);
		    const auto material = ResolveSavedMaterial(scene, object.Material);
		    if (!object.bVisible || material.GetIndex() != instance.materialAssetIndex)
		    {
			    return false;
		    }
		    const Transform baked(DirectX::XMLoadFloat4x4(&instance.worldTransform));
		    const auto& local = object.LocalTransform;
		    const bool bSamePose = SameVector(local.GetTranslation(), baked.GetTranslation()) && SameVector(local.GetRotationEuler(), baked.GetRotationEuler());
		    return bSamePose && SameVector(local.GetScale(), baked.GetScale());
	    });
	std::ranges::sort(level.objects, {}, &LevelObjectOverride::SourceRecord);
}
