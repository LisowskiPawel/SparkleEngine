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
#include <filesystem>
#include <iterator>
#include <utility>

namespace Assets
{
	static void DecodeMaterials(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, SceneLoadPackage& payload)
	{
		budget.ReserveArray<MaterialDesc>(manifest.materialAssetReferences.size());
		payload.materials.reserve(manifest.materialAssetReferences.size());

		for (const CookedSceneMaterialAssetRef& materialReference : manifest.materialAssetReferences)
		{
			const std::filesystem::path materialAssetPath = Paths::CookedResource(Paths::CookedResourceKind::Material, materialReference);
			const auto mapped = files.Map(materialAssetPath);
			payload.materials.push_back(MaterialAssetLoader::Decode(mapped.GetBytes(), budget));
		}
	}

	static void DecodeSkeletons(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, SceneLoadPackage& payload)
	{
		budget.ReserveArray<SkeletonResource>(manifest.skeletonRefs.size());
		payload.skeletons.reserve(payload.skeletons.size() + manifest.skeletonRefs.size());

		for (const CookedSceneSkeletonRef& skeletonRef : manifest.skeletonRefs)
		{
			const std::filesystem::path skeletonAssetPath = Paths::CookedResource(Paths::CookedResourceKind::Skeleton, skeletonRef);
			const auto mapped = files.Map(skeletonAssetPath);
			SkeletonResource skeleton = SkeletonAssetLoader::Load(mapped.GetBytes(), skeletonRef, budget);
			payload.skeletons.push_back(std::move(skeleton));
		}
	}

	static void DecodeAnimations(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, SceneLoadPackage& payload)
	{
		budget.ReserveArray<AnimationClipResource>(manifest.animationReferences.size());
		payload.animations.reserve(payload.animations.size() + manifest.animationReferences.size());

		for (const CookedAnimationReference& animationRef : manifest.animationReferences)
		{
			const std::filesystem::path animationAssetPath = Paths::CookedResource(Paths::CookedResourceKind::Animation, animationRef.animationAssetId);
			const auto mapped = files.Map(animationAssetPath);
			AnimationClipResource animation = AnimationAssetLoader::Load(mapped.GetBytes(), payload.skeletons, budget);
			animation.sourceInstanceId = animationRef.sourceInstanceId;
			payload.animations.push_back(std::move(animation));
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
		DecodeMaterials(manifest, files, budget, payload);
		DecodeSkeletons(manifest, files, budget, payload);
		DecodeAnimations(manifest, files, budget, payload);
		DecodeCameras(manifest, payload, budget);
		DecodeVariantNames(manifest, payload, budget);
		if (bImportLights)
		{
			DecodeLights(manifest, payload, budget);
		}
	}
}
