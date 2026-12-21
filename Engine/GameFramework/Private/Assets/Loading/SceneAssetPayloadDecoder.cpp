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
#include <utility>

namespace Assets
{
	static void DecodeSceneResources(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, SceneLoadPackage& payload)
	{
		using enum Paths::CookedResourceKind;
		const auto mapResource = [&files](Paths::CookedResourceKind kind, CookedAssetId id)
		{
			return files.Map(Paths::CookedResource(kind, id));
		};

		budget.ReserveArray<MaterialDesc>(manifest.materialAssetReferences.size());
		payload.materials.reserve(payload.materials.size() + manifest.materialAssetReferences.size());
		for (const auto id : manifest.materialAssetReferences)
		{
			const auto file = mapResource(Material, id);
			payload.materials.push_back(MaterialAssetLoader::Decode(file.GetBytes(), budget));
		}
		budget.ReserveArray<SkeletonResource>(manifest.skeletonRefs.size());
		payload.skeletons.reserve(payload.skeletons.size() + manifest.skeletonRefs.size());
		for (const auto id : manifest.skeletonRefs)
		{
			const auto file = mapResource(Skeleton, id);
			payload.skeletons.push_back(SkeletonAssetLoader::Load(file.GetBytes(), id, budget));
		}
		budget.ReserveArray<AnimationClipResource>(manifest.animationReferences.size());
		payload.animations.reserve(payload.animations.size() + manifest.animationReferences.size());
		for (const auto& reference : manifest.animationReferences)
		{
			const auto file = mapResource(Animation, reference.animationAssetId);
			auto animation = AnimationAssetLoader::Load(file.GetBytes(), payload.skeletons, budget);
			animation.sourceInstanceId = reference.sourceInstanceId;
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
		DecodeSceneResources(manifest, files, budget, payload);
		DecodeCameras(manifest, payload, budget);
		DecodeVariantNames(manifest, payload, budget);
		if (bImportLights)
		{
			DecodeLights(manifest, payload, budget);
		}
	}
}
