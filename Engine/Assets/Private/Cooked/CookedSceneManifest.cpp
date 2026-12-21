#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <span>
#include <string_view>
#include <tuple>

namespace Assets
{
	template <typename T> struct ManifestArray final
	{
		std::uint32_t CookedSceneManifestHeader::*Count;
		std::vector<T> CookedSceneManifest::*Records;
	};

	// Payload order and header count associations are shared by measurement, reading and writing.
	static constexpr auto kManifestArrays = std::tuple{
		ManifestArray{&CookedSceneManifestHeader::meshAssetReferenceCount, &CookedSceneManifest::meshAssetReferences},
		ManifestArray{&CookedSceneManifestHeader::materialAssetReferenceCount, &CookedSceneManifest::materialAssetReferences},
		ManifestArray{&CookedSceneManifestHeader::instanceCount, &CookedSceneManifest::instances},
		ManifestArray{&CookedSceneManifestHeader::instanceGroupCount, &CookedSceneManifest::instanceGroups},
		ManifestArray{&CookedSceneManifestHeader::cameraCount, &CookedSceneManifest::cameras},
		ManifestArray{&CookedSceneManifestHeader::lightCount, &CookedSceneManifest::lights},
		ManifestArray{&CookedSceneManifestHeader::skeletonRefCount, &CookedSceneManifest::skeletonRefs},
		ManifestArray{&CookedSceneManifestHeader::animationRefCount, &CookedSceneManifest::animationReferences},
		ManifestArray{&CookedSceneManifestHeader::materialVariantCount, &CookedSceneManifest::materialVariants},
		ManifestArray{&CookedSceneManifestHeader::materialVariantMappingCount, &CookedSceneManifest::materialVariantMappings}};

	std::optional<std::uint64_t> MeasureCookedSceneManifest(const CookedSceneManifestHeader& header) noexcept
	{
		if (!header.fileHeader.HasMagic(kCookedSceneManifestMagic))
		{
			return std::nullopt;
		}

		return std::apply(
			[&header]<typename... T>(ManifestArray<T>... arrays)
			{
				return (sizeof(header) + ... + (sizeof(T) * (header.*arrays.Count)));
			},
			kManifestArrays);
	}

	static CookedSceneManifest DecodeManifest(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget)
	{
		Files::BinarySpanReader reader(bytes);
		const auto header = reader.Read<CookedSceneManifestHeader>();
		if (MeasureCookedSceneManifest(header) != bytes.size())
		{
			throw Diagnostics::Error("Cooked scene manifest layout or length is invalid; recook the asset.");
		}

		budget.Reserve(reader.GetRemainingByteCount());
		budget.ReserveArray<CookedAssetId>((std::max)(header.meshAssetReferenceCount, header.materialAssetReferenceCount));
		CookedSceneManifest manifest;
		std::apply(
			[&]<typename... T>(ManifestArray<T>... arrays)
			{
				((manifest.*arrays.Records = reader.ReadArray<T>(header.*arrays.Count)), ...);
			},
			kManifestArrays);
		ValidateCookedSceneManifest(manifest);
		return manifest;
	}

	CookedSceneManifest ReadCookedSceneManifest(const std::filesystem::path& path, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget)
	{
		const auto mapped = files.Map(path);
		try
		{
			return DecodeManifest(mapped.GetBytes(), budget);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Could not decode scene manifest '{}': {}", path.generic_string(), error.what()));
		}
	}

	static std::uint32_t GetRecordCount(std::size_t count)
	{
		if (count > (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error("Cooked scene manifest record count exceeds the cooked format.");
		}

		return static_cast<std::uint32_t>(count);
	}

	void WriteCookedSceneManifest(const std::filesystem::path& path, const CookedSceneManifest& manifest)
	{
		std::apply(
			[&](const auto&... arrays)
			{
				CookedSceneManifestHeader header;
				((header.*arrays.Count = GetRecordCount((manifest.*arrays.Records).size())), ...);
				Files::WriteBinaryFile(path, header, manifest.*arrays.Records...);
			},
			kManifestArrays);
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
		ids.reserve((std::max)(manifest.meshAssetReferences.size(), manifest.materialAssetReferences.size()));
		for (std::size_t index = 0; index < manifest.meshAssetReferences.size(); ++index)
		{
			const auto& reference = manifest.meshAssetReferences[index];
			const bool bKnownKind = reference.meshAssetKind == SceneMeshKind::Static || reference.meshAssetKind == SceneMeshKind::Skeletal;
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

	static bool IsOptionalReferenceInRange(std::uint32_t index, std::size_t count, std::uint32_t absent)
	{
		return index == absent || index < count;
	}

	// Every record family uses the same indexed diagnostic at the cooked-data boundary.
	template <typename Records, typename IsValid> static void RequireValidRecords(const Records& records, std::string_view kind, IsValid isValid)
	{
		const auto invalid = std::ranges::find_if_not(records, isValid);
		if (invalid != records.end())
		{
			throw Diagnostics::Error(std::format("Cooked scene {} record {} has invalid data or references.", kind, invalid - records.begin()));
		}
	}

	static bool IsValidInstance(const CookedSceneManifest& manifest, const CookedSceneInstanceRecord& instance)
	{
		const bool bHasMesh = instance.meshAssetIndex < manifest.meshAssetReferences.size();
		if (!bHasMesh || instance.sourceInstanceId == 0)
		{
			return false;
		}
		const bool bValidMaterial = IsOptionalReferenceInRange(instance.materialAssetIndex, manifest.materialAssetReferences.size(), kInvalidCookedMaterialAssetIndex);
		const bool bValidGroup = IsOptionalReferenceInRange(instance.groupIndex, manifest.instanceGroups.size(), kInvalidCookedSceneInstanceGroupIndex);
		const bool bHasSkeleton = instance.skeletonRefIndex != kInvalidCookedSceneSkeletonRefIndex;
		const bool bSkeletalMesh = manifest.meshAssetReferences[instance.meshAssetIndex].meshAssetKind == SceneMeshKind::Skeletal;
		const bool bValidBinding = bHasSkeleton == bSkeletalMesh && IsOptionalReferenceInRange(instance.skeletonRefIndex, manifest.skeletonRefs.size(), kInvalidCookedSceneSkeletonRefIndex);
		const bool bValidReferences = bValidMaterial && bValidGroup;
		return bValidReferences && bValidBinding;
	}

	static bool IsValidGroup(const CookedSceneManifest& manifest, const CookedSceneInstanceGroupRecord& group)
	{
		const bool bHasFirstInstance = group.firstInstance < manifest.instances.size();
		const bool bRangeFits = bHasFirstInstance && group.instanceCount <= manifest.instances.size() - group.firstInstance;
		const bool bValidRange = bRangeFits && group.instanceCount != 0;
		const bool bValidMaterial = IsOptionalReferenceInRange(group.materialAssetIndex, manifest.materialAssetReferences.size(), kInvalidCookedMaterialAssetIndex);
		const bool bValidMesh = group.meshAssetIndex < manifest.meshAssetReferences.size();
		const bool bValidReferences = bValidMaterial && bValidMesh;
		const bool bValidLayout = bValidRange && group.groupKind <= SceneMeshInstanceGroupKind::AuthoredInstanceGroup;
		if (!bValidLayout || !bValidReferences)
		{
			return false;
		}

		const auto index = static_cast<std::uint32_t>(&group - manifest.instanceGroups.data());
		const auto members = std::span(manifest.instances).subspan(group.firstInstance, group.instanceCount);
		return std::ranges::all_of(members, [index](const CookedSceneInstanceRecord& instance) { return instance.groupIndex == index; });
	}

	static bool IsValidCamera(const CookedSceneCameraRecord& camera)
	{
		const bool bValidIdentity = camera.sourceNodeIndex != kInvalidCookedSceneSourceNodeIndex && Strings::IsNullTerminated(camera.name);
		return bValidIdentity && camera.projectionKind == CookedSceneCameraProjectionKind::Perspective;
	}

	static bool IsValidLight(const CookedSceneLightRecord& light)
	{
		const bool bValidIdentity = light.sourceNodeIndex != kInvalidCookedSceneLightSourceNodeIndex && Strings::IsNullTerminated(light.name);
		const bool bValidProperties = (light.flags & ~kCookedSceneLightVisible) == 0u && light.kind < SceneLightKind::Unknown;
		return bValidIdentity && bValidProperties;
	}

	void ValidateCookedSceneManifest(const CookedSceneManifest& manifest)
	{
		ValidateResourceReferences(manifest);
		RequireValidRecords(manifest.instances, "instance", [&manifest](const CookedSceneInstanceRecord& instance) { return IsValidInstance(manifest, instance); });
		RequireValidRecords(manifest.instanceGroups, "instance group", [&manifest](const CookedSceneInstanceGroupRecord& group) { return IsValidGroup(manifest, group); });
		RequireValidRecords(manifest.cameras, "camera", IsValidCamera);
		RequireValidRecords(manifest.lights, "light", IsValidLight);
		RequireValidRecords(manifest.skeletonRefs, "skeleton asset reference", [](CookedAssetId id) { return id != InvalidCookedAssetId; });
		RequireValidRecords(
			manifest.animationReferences,
			"animation reference",
			[](const CookedAnimationReference& reference) { return reference.animationAssetId != InvalidCookedAssetId && reference.sourceInstanceId != 0; });

		RequireValidRecords(
			manifest.materialVariants,
			"material variant name",
			[](const CookedSceneMaterialVariantRecord& variant) { return variant.name[0] != '\0' && Strings::IsNullTerminated(variant.name); });

		RequireValidRecords(
			manifest.materialVariantMappings,
			"material variant mapping",
			[&manifest](const CookedSceneMaterialVariantMappingRecord& mapping)
			{
				const bool bValidMeshAndVariant = mapping.meshAssetIndex < manifest.meshAssetReferences.size() && mapping.variantIndex < manifest.materialVariants.size();
				return bValidMeshAndVariant && mapping.materialAssetIndex < manifest.materialAssetReferences.size();
			});
	}
}
