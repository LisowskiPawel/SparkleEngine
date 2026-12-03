#include "PCH.h"

#include "Assets/Loading/SceneAssetPayloadDecoder.h"
#include "Assets/SceneAssetPayload.h"

#include "Assets/Cooked/LoadedSceneManifest.h"
#include "Assets/Cooked/LoadedMaterialAsset.h"
#include "Assets/CookedAssembly/CookedMaterialTranslator.h"
#include "Assets/Loaders/CookedAssetAllocationBudget.h"
#include "Assets/Loaders/AnimationAssetLoader.h"
#include "Assets/Loaders/SkeletonAssetLoader.h"
#include "Assets/Loaders/MaterialAssetLoader.h"
#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Assets/Translators/SceneAssetCameraTranslator.h"
#include "Assets/Translators/SceneAssetLightTranslator.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <filesystem>
#include <unordered_set>
#include <utility>

namespace Assets
{
	static void DecodeMaterials(const LoadedSceneManifest& manifest, CookedAssetFileSet& files, SceneAssetPayload& payload)
	{
		CookedAssetAllocationBudget& budget = files.GetAllocationBudget();
		budget.ReserveArray<MaterialDesc>(manifest.materialAssetReferences.size());
		payload.materials.reserve(manifest.materialAssetReferences.size());
		std::unordered_set<std::wstring> textureKeys;

		for (const CookedSceneMaterialAssetRef& materialReference : manifest.materialAssetReferences)
		{
			const std::filesystem::path materialAssetPath = Paths::CookedMaterialAsset(materialReference);
			const auto bytes = files.Get(materialAssetPath);
			const LoadedMaterialAsset materialAsset = MaterialAssetLoader::Decode(bytes, budget);
			budget.Reserve(bytes.size());
			MaterialDesc material = CookedMaterialTranslator::Translate(materialAsset);
			for (const CookedTextureReference& texture : material.textureReferences)
			{
				const std::filesystem::path reference(texture.texturePath);
				auto path = Filesystem::ResolveCookedTexturePath(reference).value_or(reference.lexically_normal());
				const auto key = Paths::MakePathKey(path);
				if (textureKeys.emplace(key).second)
				{
					budget.Reserve(sizeof(std::filesystem::path) + sizeof(std::wstring), 1);
					budget.Reserve(path.native().size() + key.size(), sizeof(wchar_t));
					payload.texturePaths.push_back(std::move(path));
				}
			}
			payload.materials.push_back(std::move(material));
			files.Release(materialAssetPath);
		}
	}

	static void DecodeSkeletons(const LoadedSceneManifest& manifest, CookedAssetFileSet& files, SceneAssetPayload& payload)
	{
		CookedAssetAllocationBudget& budget = files.GetAllocationBudget();
		budget.ReserveArray<SkeletonResource>(manifest.skeletonRefs.size());
		payload.skeletons.reserve(payload.skeletons.size() + manifest.skeletonRefs.size());

		for (const CookedSceneSkeletonRef& skeletonRef : manifest.skeletonRefs)
		{
			const std::filesystem::path skeletonAssetPath = Paths::CookedSkeletonAsset(skeletonRef.skeletonAssetId);
			const auto bytes = files.Get(skeletonAssetPath);
			SkeletonResource skeleton = SkeletonAssetLoader::Load(bytes, skeletonRef.skeletonAssetId, budget);
			payload.skeletons.push_back(std::move(skeleton));
			files.Release(skeletonAssetPath);
		}
	}

	static void DecodeAnimations(const LoadedSceneManifest& manifest, CookedAssetFileSet& files, SceneAssetPayload& payload)
	{
		CookedAssetAllocationBudget& budget = files.GetAllocationBudget();
		budget.ReserveArray<AnimationClipResource>(manifest.animationReferences.size());
		payload.animations.reserve(payload.animations.size() + manifest.animationReferences.size());

		for (const CookedAnimationReference& animationRef : manifest.animationReferences)
		{
			const std::filesystem::path animationAssetPath = Paths::CookedAnimationAsset(animationRef.animationAssetId);
			const auto bytes = files.Get(animationAssetPath);
			AnimationClipResource animation = AnimationAssetLoader::Load(bytes, animationRef.animationAssetId, payload.skeletons, budget);
			animation.sourceInstanceId = animationRef.sourceInstanceId;
			payload.animations.push_back(std::move(animation));
			files.Release(animationAssetPath);
		}
	}

	static void DecodeCameras(const LoadedSceneManifest& manifest, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<SceneCameraEntry>(manifest.cameras.size());
		budget.Reserve(manifest.cameras.size(), sizeof(CookedSceneCameraRecord));
		payload.cameras.reserve(payload.cameras.size() + manifest.cameras.size());
		for (const auto& camera : manifest.cameras)
		{
			payload.cameras.push_back(BuildSceneAssetCamera(camera));
		}
	}

	static void DecodeLights(const LoadedSceneManifest& manifest, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<SceneLightDesc>(manifest.lights.size());
		budget.Reserve(manifest.lights.size(), sizeof(CookedSceneLightRecord));
		payload.lights.reserve(payload.lights.size() + manifest.lights.size());
		for (const auto& light : manifest.lights)
		{
			payload.lights.push_back(BuildSceneAssetLight(light));
		}
	}

	static void DecodeVariantNames(const LoadedSceneManifest& manifest, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<std::string>(manifest.materialVariants.size());
		payload.materialVariantNames.reserve(manifest.materialVariants.size());
		for (const auto& variant : manifest.materialVariants)
		{
			payload.materialVariantNames.emplace_back(variant.name);
		}
	}

	void SceneAssetPayloadDecoder::DecodeMetadata(const LoadedSceneManifest& manifest, CookedAssetFileSet& files, bool bImportLights, SceneAssetPayload& payload)
	{
		CookedAssetAllocationBudget& budget = files.GetAllocationBudget();
		DecodeMaterials(manifest, files, payload);
		DecodeSkeletons(manifest, files, payload);
		DecodeAnimations(manifest, files, payload);
		DecodeCameras(manifest, payload, budget);
		DecodeVariantNames(manifest, payload, budget);
		if (bImportLights)
		{
			DecodeLights(manifest, payload, budget);
		}
	}
}
