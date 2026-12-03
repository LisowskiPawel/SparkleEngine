#include "PCH.h"
#include "SceneCooker.h"
#include "CookedSceneBuild.h"
#include "Animations/CookedAnimationAssetBuilder.h"
#include "Cameras/CookedSceneCameraBuilder.h"
#include "Instances/CookedSceneInstanceBuilder.h"
#include "Lights/CookedSceneLightBuilder.h"
#include "MaterialVariants/CookedSceneMaterialVariantBuilder.h"
#include "Metadata/CookedSceneMetadataBuilder.h"
#include "Skeletons/CookedSceneSkeletonBuilder.h"
#include "SourceImportOutput.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"

#include <algorithm>
#include <limits>
#include <span>

void SceneCooker::BuildManifest(const SourceImportOutput& importOutput, std::string_view sourceId, CookedSceneBuild& outBuild)
{
	outBuild.manifest = {};
	outBuild.manifest.meshAssetReferences.reserve(outBuild.outputs.meshAssets.size());
	for (const CookedMeshAssetBuild& meshAsset : outBuild.outputs.meshAssets)
	{
		outBuild.manifest.meshAssetReferences.push_back({meshAsset.assetId, meshAsset.assetKind});
	}
	outBuild.manifest.materialAssetReferences.reserve(outBuild.outputs.materialAssets.size());
	for (const CookedMaterialAssetBuild& materialAsset : outBuild.outputs.materialAssets)
	{
		outBuild.manifest.materialAssetReferences.push_back(materialAsset.assetId);
	}

	CookedSceneSkeletonBuilder::BuildSkeletons(importOutput, sourceId, outBuild);
	CookedAnimationAssetBuilder::Build(importOutput, sourceId, outBuild);
	CookedSceneInstanceBuilder::BuildInstances(importOutput, outBuild);
	CookedSceneMaterialVariantBuilder::BuildMaterialVariants(importOutput, outBuild);
	CookedSceneCameraBuilder::BuildCameras(importOutput, outBuild);
	CookedSceneLightBuilder::BuildLights(importOutput, outBuild);
	outBuild.manifest.featureFlags = CookedSceneMetadataBuilder::BuildFeatureFlags(importOutput);

	const auto sourceInstanceId = Hash::Fnv1a64(sourceId);
	if (sourceInstanceId == 0)
	{
		throw Diagnostics::Error("Scene source hashes to the reserved null instance identity.");
	}
	outBuild.manifest.sourceInstances.push_back(sourceInstanceId);
	for (auto& instance : outBuild.manifest.instances)
	{
		instance.sourceInstanceId = sourceInstanceId;
	}
	for (auto& animation : outBuild.manifest.animationReferences)
	{
		animation.sourceInstanceId = sourceInstanceId;
	}
}

template <typename T> static std::uint32_t AppendManifestRecords(std::vector<T>& product, const std::vector<T>& source)
{
	constexpr auto limit = (std::numeric_limits<std::uint32_t>::max)();
	if (product.size() >= limit || source.size() >= limit - product.size())
	{
		throw Diagnostics::Error("Prepared scene exceeds its manifest index range.");
	}
	const auto first = static_cast<std::uint32_t>(product.size());
	product.insert(product.end(), source.begin(), source.end());
	return first;
}

static void RebaseOptionalIndex(std::uint32_t& index, std::uint32_t first)
{
	if (index != (std::numeric_limits<std::uint32_t>::max)())
	{
		index += first;
	}
}

void SceneCooker::AppendSceneManifest(const CookedSceneManifestBuildData& source, CookedSceneManifestBuildData& product)
{
	for (const auto instance : source.sourceInstances)
	{
		if (std::ranges::find(product.sourceInstances, instance) != product.sourceInstances.end())
		{
			throw Diagnostics::Error("Prepared scene contains a duplicate source instance identity.");
		}
		product.sourceInstances.push_back(instance);
	}

	using Assets::CookedSceneInstanceRecord;
	const auto mesh = AppendManifestRecords(product.meshAssetReferences, source.meshAssetReferences);
	const auto material = AppendManifestRecords(product.materialAssetReferences, source.materialAssetReferences);
	const auto skeleton = AppendManifestRecords(product.skeletonRefs, source.skeletonRefs);
	const auto variant = AppendManifestRecords(product.materialVariants, source.materialVariants);
	const auto instance = AppendManifestRecords(product.instances, source.instances);
	const auto group = AppendManifestRecords(product.instanceGroups, source.instanceGroups);
	for (auto& record : std::span<CookedSceneInstanceRecord>(product.instances).subspan(instance))
	{
		record.meshAssetIndex += mesh;
		RebaseOptionalIndex(record.materialAssetIndex, material);
		RebaseOptionalIndex(record.groupIndex, group);
		RebaseOptionalIndex(record.skeletonRefIndex, skeleton);
	}
	for (auto& record : std::span(product.instanceGroups).subspan(group))
	{
		record.meshAssetIndex += mesh;
		RebaseOptionalIndex(record.materialAssetIndex, material);
		record.firstInstance += instance;
	}
	const auto mapping = AppendManifestRecords(product.materialVariantMappings, source.materialVariantMappings);
	for (auto& record : std::span(product.materialVariantMappings).subspan(mapping))
	{
		record.meshAssetIndex += mesh;
		record.materialAssetIndex += material;
		record.variantIndex += variant;
	}
	AppendManifestRecords(product.animationReferences, source.animationReferences);
	AppendManifestRecords(product.cameras, source.cameras);
	AppendManifestRecords(product.lights, source.lights);
	product.featureFlags |= source.featureFlags;
}
