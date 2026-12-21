#include "Assets/Loading/SceneAssetPayloadDecoder.h"
#include "Level/Loading/SceneLoadPackage.h"

#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Loaders/AnimationAssetLoader.h"
#include "Assets/Loaders/SkeletonAssetLoader.h"
#include "Assets/Public/Cooked/MaterialAssetLoader.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Translators/SceneAssetObjectTranslator.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace Assets
{
	static CookedAssetId ResourceAssetId(CookedAssetId assetId) noexcept { return assetId; }
	static CookedAssetId ResourceAssetId(const CookedAnimationReference& reference) noexcept { return reference.animationAssetId; }

	template <typename Reference, typename Resource, typename Decode>
	static void DecodeSceneResources(
		const std::vector<Reference>& references,
		Paths::CookedResourceKind kind,
		const Files::FileSetReadScope& files,
		CookedAssetAllocationBudget& budget,
		std::vector<Resource>& output,
		Decode decode)
	{
		budget.ReserveArray<Resource>(references.size());
		output.reserve(output.size() + references.size());
		for (const auto& reference : references)
		{
			const CookedAssetId assetId = ResourceAssetId(reference);
			const auto mapped = files.Map(Paths::CookedResource(kind, assetId));
			output.push_back(decode(mapped.GetBytes(), reference));
		}
	}

	static void DecodeCameras(const CookedSceneManifest& manifest, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget)
	{
		budget.Reserve(manifest.cameras.size(), sizeof(SceneCameraEntry) + sizeof(CookedSceneCameraRecord));
		payload.cameras.reserve(payload.cameras.size() + manifest.cameras.size());
		std::ranges::transform(manifest.cameras, std::back_inserter(payload.cameras), BuildSceneAssetCamera);
	}

	static void DecodeLights(const CookedSceneManifest& manifest, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget)
	{
		budget.Reserve(manifest.lights.size(), sizeof(SceneLightDesc) + sizeof(CookedSceneLightRecord));
		payload.lights.reserve(payload.lights.size() + manifest.lights.size());
		std::ranges::transform(manifest.lights, std::back_inserter(payload.lights), BuildSceneAssetLight);
	}

	static void DecodeVariantNames(const CookedSceneManifest& manifest, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<std::string>(manifest.materialVariants.size());
		payload.materialVariantNames.reserve(manifest.materialVariants.size());
		for (const auto& variant : manifest.materialVariants)
		{
			payload.materialVariantNames.emplace_back(variant.name);
		}
	}

	void DecodeSceneMetadata(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, bool bImportLights, SceneLoadPackage& payload)
	{
		using enum Paths::CookedResourceKind;
		DecodeSceneResources(manifest.materialAssetReferences, Material, files, budget, payload.materials,
			[&budget](auto bytes, CookedAssetId) { return MaterialAssetLoader::Decode(bytes, budget); });
		DecodeSceneResources(manifest.skeletonRefs, Skeleton, files, budget, payload.skeletons,
			[&budget](auto bytes, CookedAssetId assetId) { return SkeletonAssetLoader::Load(bytes, assetId, budget); });
		DecodeSceneResources(manifest.animationReferences, Animation, files, budget, payload.animations,
			[&payload, &budget](auto bytes, const CookedAnimationReference& reference)
			{
				auto animation = AnimationAssetLoader::Load(bytes, payload.skeletons, budget);
				animation.sourceInstanceId = reference.sourceInstanceId;
				return animation;
			});
		DecodeCameras(manifest, payload, budget);
		DecodeVariantNames(manifest, payload, budget);
		if (bImportLights)
		{
			DecodeLights(manifest, payload, budget);
		}
	}
}
