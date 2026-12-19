#include "PCH.h"

#include "Assets/Loaders/SceneManifestLoader.h"

#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Cooked/CookedAssetByteReader.h"
#include "Assets/Public/Publication/CookedAssetFileSet.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <algorithm>
#include <format>

namespace Assets
{
	static CookedSceneManifest Decode(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget)
	{
		CookedAssetByteReader reader(bytes, budget);
		const auto header = reader.Read<CookedSceneManifestHeader>();
		if (MeasureCookedSceneManifest(header) != bytes.size())
		{
			throw Diagnostics::Error("Cooked scene manifest layout or length is invalid; recook the asset.");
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
