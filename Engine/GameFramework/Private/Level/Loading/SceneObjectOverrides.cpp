#include "PCH.h"
#include "Level/Loading/SceneObjectOverrides.h"

#include "Assets/Cooked/LoadedSceneManifest.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Level/LevelDesc.h"
#include "World/SceneMeshInstanceData.h"

#include <algorithm>

namespace Assets
{
	void ValidateSceneCamera(const LevelDesc& description, const LoadedSceneManifest& manifest)
	{
		if (description.sceneCamera && *description.sceneCamera != kUseLevelCamera && *description.sceneCamera >= manifest.cameras.size())
		{
			throw Diagnostics::Error("Saved scene camera record is unavailable.");
		}
	}

	static CookedAssetId BaseMaterial(const LoadedSceneManifest& manifest, const CookedSceneInstanceRecord& instance)
	{
		return instance.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? InvalidCookedAssetId : manifest.materialAssetReferences[instance.materialAssetIndex];
	}

	static const CookedSceneInstanceRecord& ResolveSourceObject(const LoadedSceneManifest& manifest, const LevelObjectOverride& object)
	{
		if (object.SourceRecord >= manifest.instances.size())
		{
			throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
		}
		const auto& instance = manifest.instances[object.SourceRecord];
		if (object.SourceInstance == 0 || object.SourceInstance != instance.sourceInstanceId || object.SourceNode != instance.sourceNodeIndex)
		{
			throw Diagnostics::Error("Saved scene object does not match its cooked source instance and node.");
		}
		return instance;
	}

	void ApplySceneObjectOverrides(const LevelDesc& description, const LoadedSceneManifest& manifest, std::span<ECS::SceneMeshInstanceData> meshes)
	{
		if (description.objects.empty())
		{
			return;
		}
		for (const auto& object : description.objects)
		{
			ResolveSourceObject(manifest, object);
		}
		for (auto& mesh : meshes)
		{
			const auto record = mesh.Source.SourceRecord;
			const auto found = std::ranges::lower_bound(description.objects, record, {}, &LevelObjectOverride::SourceRecord);
			if (found == description.objects.end() || found->SourceRecord != record)
			{
				continue;
			}
			const auto& instance = manifest.instances[record];
			if (found->Material != BaseMaterial(manifest, instance))
			{
				const auto mapping = std::ranges::find_if(
				    manifest.materialVariantMappings,
				    [&](const CookedSceneMaterialVariantMappingRecord& candidate)
				    { return candidate.meshAssetIndex == instance.meshAssetIndex && manifest.materialAssetReferences[candidate.materialAssetIndex] == found->Material; });
				if (mapping == manifest.materialVariantMappings.end())
				{
					throw Diagnostics::Error("Saved material is unavailable for its cooked scene object.");
				}
				mesh.Material = MaterialHandle(mapping->materialAssetIndex);
			}
			mesh.LocalTransform = found->LocalTransform;
			mesh.bVisible = found->bVisible;
		}
	}

	static bool SameVector(const DirectX::XMFLOAT3& left, const DirectX::XMFLOAT3& right) noexcept
	{
		const auto epsilon = DirectX::XMVectorReplicate(0.000001f);
		return DirectX::XMVector3NearEqual(DirectX::XMLoadFloat3(&left), DirectX::XMLoadFloat3(&right), epsilon);
	}

	void KeepChangedSceneObjects(LevelDesc& description, const LoadedSceneManifest& manifest)
	{
		std::erase_if(
		    description.objects,
		    [&](const LevelObjectOverride& object)
		    {
			    const auto& instance = ResolveSourceObject(manifest, object);
			    const Transform baked(DirectX::XMLoadFloat4x4(&instance.worldTransform));
			    const auto& local = object.LocalTransform;
			    return object.bVisible && object.Material == BaseMaterial(manifest, instance) && SameVector(local.GetTranslation(), baked.GetTranslation())
			        && SameVector(local.GetRotationEuler(), baked.GetRotationEuler()) && SameVector(local.GetScale(), baked.GetScale());
		    });
		std::ranges::sort(description.objects, {}, &LevelObjectOverride::SourceRecord);
	}
}
