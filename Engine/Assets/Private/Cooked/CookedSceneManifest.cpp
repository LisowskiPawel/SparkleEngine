#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <span>
#include <string_view>

namespace Assets
{
	std::optional<std::uint64_t> MeasureCookedSceneManifest(const CookedSceneManifestHeader& header) noexcept
	{
		if (!header.fileHeader.HasMagic(kCookedSceneManifestMagic))
		{
			return std::nullopt;
		}

		return sizeof(header) + sizeof(CookedSceneMeshAssetRef) * header.meshAssetReferenceCount + sizeof(CookedSceneMaterialAssetRef) * header.materialAssetReferenceCount
		    + sizeof(CookedSceneInstanceRecord) * header.instanceCount + sizeof(CookedSceneInstanceGroupRecord) * header.instanceGroupCount + sizeof(CookedSceneCameraRecord) * header.cameraCount
		    + sizeof(CookedSceneLightRecord) * header.lightCount + sizeof(CookedSceneSkeletonRef) * header.skeletonRefCount + sizeof(CookedAnimationReference) * header.animationRefCount
		    + sizeof(CookedSceneMaterialVariantRecord) * header.materialVariantCount + sizeof(CookedSceneMaterialVariantMappingRecord) * header.materialVariantMappingCount;
	}

	static void RequireUniqueAssetIds(std::span<CookedAssetId> ids)
	{
		std::ranges::sort(ids);
		if (std::ranges::adjacent_find(ids) != ids.end())
		{
			throw Diagnostics::Error("Cooked scene contains duplicate resource asset references.");
		}
	}

	static void ValidateResourceReferences(const CookedSceneManifest& manifest)
	{
		std::vector<CookedAssetId> ids;
		ids.reserve((std::max) (manifest.meshAssetReferences.size(), manifest.materialAssetReferences.size()));
		for (std::size_t index = 0; index < manifest.meshAssetReferences.size(); ++index)
		{
			const auto& reference = manifest.meshAssetReferences[index];
			const bool bKnownKind = reference.meshAssetKind == CookedMeshAssetKind::Static || reference.meshAssetKind == CookedMeshAssetKind::Skeletal;
			if (reference.meshAssetId == InvalidCookedAssetId || !bKnownKind)
			{
				throw Diagnostics::Error(std::format("Cooked scene mesh reference {} has an invalid asset ID or kind.", index));
			}
			ids.push_back(reference.meshAssetId);
		}
		RequireUniqueAssetIds(ids);

		ids.assign(manifest.materialAssetReferences.begin(), manifest.materialAssetReferences.end());
		if (std::ranges::find(ids, InvalidCookedAssetId) != ids.end())
		{
			throw Diagnostics::Error("Cooked scene contains an invalid material asset reference.");
		}
		RequireUniqueAssetIds(ids);
	}

	static void RequireReference(std::uint32_t index, std::size_t count, std::size_t record, std::string_view field)
	{
		if (index >= count)
		{
			throw Diagnostics::Error(std::format("Cooked scene {} in record {} has index {} with {} entries available.", field, record, index, count));
		}
	}

	static void ValidateInstances(const CookedSceneManifest& manifest)
	{
		for (std::size_t index = 0; index < manifest.instances.size(); ++index)
		{
			const auto& instance = manifest.instances[index];
			if (instance.sourceInstanceId == 0)
			{
				throw Diagnostics::Error(std::format("Cooked scene instance {} has an invalid source identity.", index));
			}

			RequireReference(instance.meshAssetIndex, manifest.meshAssetReferences.size(), index, "instance mesh reference");
			if (instance.materialAssetIndex != kInvalidCookedMaterialAssetIndex)
			{
				RequireReference(instance.materialAssetIndex, manifest.materialAssetReferences.size(), index, "instance material reference");
			}
			if (instance.groupIndex != kInvalidCookedSceneInstanceGroupIndex)
			{
				RequireReference(instance.groupIndex, manifest.instanceGroups.size(), index, "instance group reference");
			}

			const bool bHasSkeleton = instance.skeletonRefIndex != kInvalidCookedSceneSkeletonRefIndex;
			const bool bSkeletalMesh = manifest.meshAssetReferences[instance.meshAssetIndex].meshAssetKind == CookedMeshAssetKind::Skeletal;
			if (bHasSkeleton != bSkeletalMesh)
			{
				throw Diagnostics::Error(std::format("Cooked scene instance {} has a skeleton binding that does not match its mesh kind.", index));
			}
			if (bHasSkeleton)
			{
				RequireReference(instance.skeletonRefIndex, manifest.skeletonRefs.size(), index, "instance skeleton reference");
			}
		}
	}

	static void ValidateGroupRange(const CookedSceneManifest& manifest, const CookedSceneInstanceGroupRecord& group, std::size_t groupIndex)
	{
		const bool bHasFirstInstance = group.firstInstance < manifest.instances.size();
		const bool bRangeFits = bHasFirstInstance && group.instanceCount <= manifest.instances.size() - group.firstInstance;
		if (group.instanceCount == 0 || !bRangeFits)
		{
			throw Diagnostics::Error(std::format("Cooked scene instance group {} has an invalid range (first {}, count {}).", groupIndex, group.firstInstance, group.instanceCount));
		}

		const auto members = std::span(manifest.instances).subspan(group.firstInstance, group.instanceCount);
		for (const auto& instance : members)
		{
			if (instance.groupIndex != groupIndex)
			{
				throw Diagnostics::Error(std::format("Cooked scene instance group {} contains an instance assigned to group {}.", groupIndex, instance.groupIndex));
			}
		}
	}

	static void ValidateInstanceGroups(const CookedSceneManifest& manifest)
	{
		for (std::size_t index = 0; index < manifest.instanceGroups.size(); ++index)
		{
			const auto& group = manifest.instanceGroups[index];
			RequireReference(group.meshAssetIndex, manifest.meshAssetReferences.size(), index, "group mesh reference");
			if (group.materialAssetIndex != kInvalidCookedMaterialAssetIndex)
			{
				RequireReference(group.materialAssetIndex, manifest.materialAssetReferences.size(), index, "group material reference");
			}
			ValidateGroupRange(manifest, group, index);

			const bool bInstanced = group.groupKind == CookedSceneInstanceGroupKind::SharedMeshReference || group.groupKind == CookedSceneInstanceGroupKind::AuthoredInstanceGroup;
			if (!bInstanced && group.groupKind != CookedSceneInstanceGroupKind::None)
			{
				throw Diagnostics::Error(std::format("Cooked scene instance group {} has an unknown kind.", index));
			}
		}
	}

	static void ValidateCameras(const CookedSceneManifest& manifest)
	{
		for (std::size_t index = 0; index < manifest.cameras.size(); ++index)
		{
			const auto& camera = manifest.cameras[index];
			const bool bValidIdentity = camera.sourceNodeIndex != kInvalidCookedSceneSourceNodeIndex && Strings::IsNullTerminated(camera.name);
			if (!bValidIdentity || camera.projectionKind != CookedSceneCameraProjectionKind::Perspective)
			{
				throw Diagnostics::Error(std::format("Cooked scene camera {} has an invalid identity or unsupported projection.", index));
			}
		}
	}

	static void ValidateLights(const CookedSceneManifest& manifest)
	{
		for (std::size_t index = 0; index < manifest.lights.size(); ++index)
		{
			const auto& light = manifest.lights[index];
			const bool bValidIdentity = light.sourceNodeIndex != kInvalidCookedSceneLightSourceNodeIndex && Strings::IsNullTerminated(light.name);
			const bool bValidStructure = bValidIdentity && (light.flags & ~1u) == 0u;
			const bool bKnownKind = light.kind < CookedSceneLightKind::Unknown;
			if (!bValidStructure || !bKnownKind)
			{
				throw Diagnostics::Error(std::format("Cooked scene light {} has invalid metadata or an unknown kind.", index));
			}
		}
	}

	static void ValidateSkeletalReferences(const CookedSceneManifest& manifest)
	{
		if (std::ranges::find(manifest.skeletonRefs, InvalidCookedAssetId) != manifest.skeletonRefs.end())
		{
			throw Diagnostics::Error("Cooked scene contains an invalid skeleton asset reference.");
		}
		for (std::size_t index = 0; index < manifest.animationReferences.size(); ++index)
		{
			const auto& reference = manifest.animationReferences[index];
			if (reference.animationAssetId == InvalidCookedAssetId || reference.sourceInstanceId == 0)
			{
				throw Diagnostics::Error(std::format("Cooked scene animation reference {} has an invalid asset or instance ID.", index));
			}
		}
	}

	static void ValidateMaterialVariants(const CookedSceneManifest& manifest)
	{
		for (std::size_t index = 0; index < manifest.materialVariants.size(); ++index)
		{
			const auto& name = manifest.materialVariants[index].name;
			if (name[0] == '\0' || !Strings::IsNullTerminated(name))
			{
				throw Diagnostics::Error(std::format("Cooked scene material variant {} has an invalid name.", index));
			}
		}

		for (std::size_t index = 0; index < manifest.materialVariantMappings.size(); ++index)
		{
			const auto& mapping = manifest.materialVariantMappings[index];
			RequireReference(mapping.meshAssetIndex, manifest.meshAssetReferences.size(), index, "variant mesh reference");
			RequireReference(mapping.variantIndex, manifest.materialVariants.size(), index, "variant reference");
			RequireReference(mapping.materialAssetIndex, manifest.materialAssetReferences.size(), index, "variant material reference");
		}
	}

	void ValidateCookedSceneManifest(const CookedSceneManifest& manifest)
	{
		ValidateResourceReferences(manifest);
		ValidateInstances(manifest);
		ValidateInstanceGroups(manifest);
		ValidateCameras(manifest);
		ValidateLights(manifest);
		ValidateSkeletalReferences(manifest);
		ValidateMaterialVariants(manifest);
	}
}
