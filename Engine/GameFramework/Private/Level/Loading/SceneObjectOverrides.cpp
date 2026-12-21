#include "Level/Loading/SceneObjectOverrides.h"

#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Level/LevelDesc.h"

#include <algorithm>

namespace Assets
{
	void ValidateSceneCamera(std::optional<std::uint32_t> sceneCamera, const CookedSceneManifest& manifest)
	{
		if (!sceneCamera || *sceneCamera == kUseLevelCamera)
		{
			return;
		}
		const auto index = *sceneCamera;
		if (index >= manifest.cameras.size())
		{
			throw Diagnostics::Error("Saved perspective camera is unavailable in the cooked scene.");
		}
	}

	static CookedAssetId BaseMaterial(const CookedSceneManifest& manifest, const CookedSceneInstanceRecord& instance)
	{
		return instance.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? InvalidCookedAssetId : manifest.materialAssetReferences[instance.materialAssetIndex];
	}

	static const CookedSceneInstanceRecord& ResolveSourceObject(const CookedSceneManifest& manifest, const LevelObjectOverride& object)
	{
		if (object.SourceRecord >= manifest.instances.size())
		{
			throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
		}
		const auto& instance = manifest.instances[object.SourceRecord];
		const auto& mesh = manifest.meshAssetReferences[instance.meshAssetIndex];
		const bool bSourceMatches = object.SourceInstance == instance.sourceInstanceId && object.SourceNode == instance.sourceNodeIndex;
		if (!bSourceMatches || object.MeshAssetId != mesh.meshAssetId)
		{
			throw Diagnostics::Error("Saved scene object does not match its cooked source or mesh.");
		}
		return instance;
	}

	static MaterialHandle ResolveSavedMaterial(const CookedSceneManifest& manifest, const CookedSceneInstanceRecord& instance, CookedAssetId material)
	{
		if (material == BaseMaterial(manifest, instance))
		{
			return instance.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? MaterialHandle::Invalid() : MaterialHandle(instance.materialAssetIndex);
		}
		const auto mapping = std::ranges::find_if(
			manifest.materialVariantMappings,
			[&](const CookedSceneMaterialVariantMappingRecord& candidate)
			{
				return candidate.meshAssetIndex == instance.meshAssetIndex && manifest.materialAssetReferences[candidate.materialAssetIndex] == material;
			});
		if (mapping == manifest.materialVariantMappings.end())
		{
			throw Diagnostics::Error("Saved material is unavailable for its cooked scene object.");
		}
		return MaterialHandle(mapping->materialAssetIndex);
	}

	MaterialHandle ResolveSceneObjectMaterial(const CookedSceneManifest& manifest, const LevelObjectOverride& object)
	{
		const auto& instance = ResolveSourceObject(manifest, object);
		return ResolveSavedMaterial(manifest, instance, object.Material);
	}

	static bool SameVector(const DirectX::XMFLOAT3& left, const DirectX::XMFLOAT3& right) noexcept
	{
		const auto epsilon = DirectX::XMVectorReplicate(0.000001f);
		return DirectX::XMVector3NearEqual(DirectX::XMLoadFloat3(&left), DirectX::XMLoadFloat3(&right), epsilon);
	}

	void KeepChangedSceneObjects(LevelDesc& description, const CookedSceneManifest& manifest)
	{
		std::erase_if(
			description.objects,
			[&](const LevelObjectOverride& object)
			{
				const auto& instance = ResolveSourceObject(manifest, object);
				const auto material = ResolveSavedMaterial(manifest, instance, object.Material);
				const bool bKeepsSourceMaterial = material.GetIndex() == instance.materialAssetIndex;
				const Transform baked(DirectX::XMLoadFloat4x4(&instance.worldTransform));
				const auto& local = object.LocalTransform;
				return object.bVisible && bKeepsSourceMaterial && SameVector(local.GetTranslation(), baked.GetTranslation()) && SameVector(local.GetRotationEuler(), baked.GetRotationEuler())
					&& SameVector(local.GetScale(), baked.GetScale());
			});
		std::ranges::sort(description.objects, {}, &LevelObjectOverride::SourceRecord);
	}
}
