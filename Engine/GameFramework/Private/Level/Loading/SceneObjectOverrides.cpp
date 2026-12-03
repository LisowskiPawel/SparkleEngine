#include "PCH.h"
#include "Level/Loading/SceneObjectOverrides.h"

#include "Assets/Cooked/LoadedSceneManifest.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Level/LevelDesc.h"
#include "World/SceneMeshInstanceData.h"

#include <algorithm>

namespace Assets
{
	void ValidateSceneCamera(std::optional<std::uint32_t> sceneCamera, const LoadedSceneManifest& manifest)
	{
		if (!sceneCamera || *sceneCamera == kUseLevelCamera)
		{
			return;
		}
		const auto index = *sceneCamera;
		if (index >= manifest.cameras.size() || manifest.cameras[index].projectionKind != CookedSceneCameraProjectionKind::Perspective)
		{
			throw Diagnostics::Error("Saved perspective camera is unavailable in the cooked scene.");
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
		const auto& mesh = manifest.meshAssetReferences[instance.meshAssetIndex];
		const bool bSourceMatches = object.SourceInstance == instance.sourceInstanceId && object.SourceNode == instance.sourceNodeIndex;
		if (!bSourceMatches || object.MeshAssetId != mesh.meshAssetId)
		{
			throw Diagnostics::Error("Saved scene object does not match its cooked source or mesh.");
		}
		return instance;
	}

	static MaterialHandle ResolveSavedMaterial(const LoadedSceneManifest& manifest, const CookedSceneInstanceRecord& instance, CookedAssetId material)
	{
		if (material == BaseMaterial(manifest, instance))
		{
			return instance.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? MaterialHandle::Invalid() : MaterialHandle(instance.materialAssetIndex);
		}
		const auto mapping = std::ranges::find_if(
		    manifest.materialVariantMappings,
		    [&](const CookedSceneMaterialVariantMappingRecord& candidate)
		    { return candidate.meshAssetIndex == instance.meshAssetIndex && manifest.materialAssetReferences[candidate.materialAssetIndex] == material; });
		if (mapping == manifest.materialVariantMappings.end())
		{
			throw Diagnostics::Error("Saved material is unavailable for its cooked scene object.");
		}
		return MaterialHandle(mapping->materialAssetIndex);
	}

	void ApplySceneObjectOverrides(std::span<const LevelObjectOverride> objects, const LoadedSceneManifest& manifest, std::span<ECS::SceneMeshInstanceData> meshes)
	{
		if (objects.empty())
		{
			return;
		}
		for (const auto& object : objects)
		{
			ResolveSourceObject(manifest, object);
		}
		for (auto& mesh : meshes)
		{
			const auto record = mesh.Source.SourceRecord;
			const auto found = std::ranges::lower_bound(objects, record, {}, &LevelObjectOverride::SourceRecord);
			if (found == objects.end() || found->SourceRecord != record)
			{
				continue;
			}
			const auto& instance = manifest.instances[record];
			mesh.Material = ResolveSavedMaterial(manifest, instance, found->Material);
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
			    (void) ResolveSavedMaterial(manifest, instance, object.Material);
			    const Transform baked(DirectX::XMLoadFloat4x4(&instance.worldTransform));
			    const auto& local = object.LocalTransform;
			    return object.bVisible && object.Material == BaseMaterial(manifest, instance) && SameVector(local.GetTranslation(), baked.GetTranslation())
			        && SameVector(local.GetRotationEuler(), baked.GetRotationEuler()) && SameVector(local.GetScale(), baked.GetScale());
		    });
		std::ranges::sort(description.objects, {}, &LevelObjectOverride::SourceRecord);
	}
}
