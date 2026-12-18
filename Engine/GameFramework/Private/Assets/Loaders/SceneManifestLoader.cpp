#include "PCH.h"

#include "Assets/Loaders/SceneManifestLoader.h"

#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"
#include "Assets/Loaders/CookedAssetByteReader.h"
#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

#include <algorithm>
#include <format>

namespace Assets
{
	static CookedSceneManifest Decode(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget)
	{
		CookedAssetByteReader reader(bytes, budget);
		const auto header = reader.Read<CookedSceneManifestHeader>();
		if (!header.fileHeader.HasMagic(kCookedSceneManifestMagic))
		{
			throw Diagnostics::Error("Invalid cooked scene manifest magic");
		}

		CookedSceneManifest manifest{
		    .meshAssetReferences = reader.ReadArray<CookedSceneMeshAssetRef>(header.meshAssetReferenceCount),
		    .materialAssetReferences = reader.ReadArray<CookedSceneMaterialAssetRef>(header.materialAssetReferenceCount),
		    .instances = reader.ReadArray<CookedSceneInstanceRecord>(header.instanceCount),
		    .instanceGroups = reader.ReadArray<CookedSceneInstanceGroupRecord>(header.instanceGroupCount),
		    .cameras = reader.ReadArray<CookedSceneCameraRecord>(header.cameraCount),
		    .lights = reader.ReadArray<CookedSceneLightRecord>(header.lightCount),
		    .skeletonRefs = reader.ReadArray<CookedSceneSkeletonRef>(header.skeletonRefCount),
		    .animationReferences = reader.ReadArray<CookedAnimationReference>(header.animationRefCount),
		    .materialVariants = reader.ReadArray<CookedSceneMaterialVariantRecord>(header.materialVariantCount),
		    .materialVariantMappings = reader.ReadArray<CookedSceneMaterialVariantMappingRecord>(header.materialVariantMappingCount)};

		if (reader.GetRemainingByteCount() != 0)
		{
			throw Diagnostics::Error("Cooked scene manifest contains unexpected trailing bytes");
		}

		budget.ReserveArray<CookedAssetId>((std::max) (header.meshAssetReferenceCount, header.materialAssetReferenceCount));
		ValidateCookedSceneManifest(manifest);
		return manifest;
	}

	CookedSceneManifest SceneManifestLoader::Read(const std::filesystem::path& sceneAsset, const CookedAssetFileSet& files)
	{
		const auto path = Paths::CookedSceneAsset(sceneAsset);
		const auto mapped = files.Map(path);
		try
		{
			return Decode(mapped.GetBytes(), files.GetAllocationBudget());
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Could not decode scene manifest '{}': {}", path.generic_string(), error.what()));
		}
	}
}
