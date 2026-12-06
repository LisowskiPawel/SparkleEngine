#include "PCH.h"
#include "SceneCooker.h"
#include "CookedSceneBuild.h"
#include "Animations/CookedAnimationAssetBuilder.h"
#include "Cameras/CookedSceneCameraBuilder.h"
#include "Instances/CookedSceneInstanceBuilder.h"
#include "Lights/CookedSceneLightBuilder.h"
#include "MaterialVariants/CookedSceneMaterialVariantBuilder.h"
#include "Skeletons/CookedSceneSkeletonBuilder.h"
#include "Types/ImportedScene.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"

void SceneCooker::BuildManifest(const ImportedScene& importedScene, std::string_view sourceId, CookedSceneBuild& outBuild)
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
	CookedSceneMaterialVariantBuilder::BuildMaterialVariants(importedScene, outBuild);
	CookedSceneCameraBuilder::BuildCameras(importedScene.cameras, outBuild.manifest.cameras);
	CookedSceneLightBuilder::BuildLights(importedScene.lights, outBuild.manifest.lights);
}
