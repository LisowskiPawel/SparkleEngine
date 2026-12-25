#include "Assets/SceneAssetPayloadDecoder.h"
#include "Assets/SceneLoadPackage.h"

#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/AnimationAssetLoader.h"
#include "Assets/SkeletonAssetLoader.h"
#include "Assets/Public/Cooked/MaterialAssetLoader.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <utility>

namespace Assets
{
	void DecodeSceneResources(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, SceneLoadPackage& payload)
	{
		using enum Paths::CookedResourceKind;
		const auto mapResource = [&files](Paths::CookedResourceKind kind, CookedAssetId id)
		{
			const auto path = Paths::CookedResource(kind, id);
			return files.Map(path);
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
}
