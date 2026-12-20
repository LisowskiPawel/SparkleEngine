#include "SceneCooker.h"
#include "CookedSceneBuild.h"
#include "Animations/CookedAnimationAssetBuilder.h"
#include "Instances/CookedSceneInstanceBuilder.h"
#include "Skeletons/CookedSceneSkeletonBuilder.h"
#include "Types/ImportedScene.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"

#include <utility>

void SceneCooker::BuildManifest(ImportedScene&& importedScene, std::string_view sourceId, CookedSceneBuild& outBuild)
{
	outBuild.sourceInstanceId = Hash::Fnv1a64(sourceId);
	if (outBuild.sourceInstanceId == 0)
	{
		throw Diagnostics::Error("Scene source hashes to the reserved null instance identity.");
	}
	outBuild.manifest.meshAssetReferences.reserve(outBuild.outputs.meshAssets.size());
	for (const CookedMeshAssetBuild& meshAsset : outBuild.outputs.meshAssets)
	{
		outBuild.manifest.meshAssetReferences.push_back({meshAsset.assetId, meshAsset.GetAssetKind()});
	}
	outBuild.manifest.materialAssetReferences.reserve(outBuild.outputs.materialAssets.size());
	for (const CookedMaterialAssetBuild& materialAsset : outBuild.outputs.materialAssets)
	{
		outBuild.manifest.materialAssetReferences.push_back(materialAsset.assetId);
	}

	CookedSceneSkeletonBuilder::BuildSkeletons(importedScene, sourceId, outBuild);
	CookedAnimationAssetBuilder::Build(importedScene, sourceId, outBuild);
	CookedSceneInstanceBuilder::BuildInstances(importedScene, outBuild);
	outBuild.manifest.materialVariants = std::move(importedScene.materialVariants);
	outBuild.manifest.materialVariantMappings = std::move(importedScene.materialVariantMappings);
	outBuild.manifest.cameras = std::move(importedScene.cameras);
	outBuild.manifest.lights = std::move(importedScene.lights);
}
