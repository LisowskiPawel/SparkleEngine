#include "CookedSceneGenerationWriter.h"

#include "CookedSceneBuild.h"
#include "CookedMeshAssetWriter.h"
#include "WriteOzzArchive.h"
#include "CookedSceneManifestWriter.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "MaterialCooker.h"

#include <vector>

std::vector<Files::FilePublication> CookedSceneGenerationWriter::Stage(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::FileSetPublisher& publisher)
{
	Assets::ValidateCookedSceneManifest(build.manifest);
	std::vector<Files::FilePublication> products;
	const auto stage = [&](const std::filesystem::path& output) -> const std::filesystem::path&
	{
		return products.emplace_back(publisher.StageFile(output)).StagedPath;
	};
	for (const auto& asset : build.outputs.meshAssets)
	{
		const auto& stagedPath = stage(Paths::CookedResource(Paths::CookedResourceKind::Mesh, asset.assetId));
		CookedMeshAssetWriter::Write(asset, stagedPath);
	}
	for (const auto& asset : build.outputs.materialAssets)
	{
		const auto& stagedPath = stage(Paths::CookedResource(Paths::CookedResourceKind::Material, asset.assetId));
		MaterialCooker::WriteMaterialAsset(asset, stagedPath);
	}
	for (const auto& asset : build.outputs.skeletonAssets)
	{
		const auto& stagedPath = stage(Paths::CookedResource(Paths::CookedResourceKind::Skeleton, asset.assetId));
		WriteCookedSkeleton(asset, stagedPath);
	}
	for (const auto& asset : build.outputs.animationAssets)
	{
		const auto& stagedPath = stage(Paths::CookedResource(Paths::CookedResourceKind::Animation, asset.assetId));
		WriteCookedAnimation(asset, stagedPath);
	}
	const auto& stagedPath = stage(Paths::CookedSceneAsset(sceneAsset));
	CookedSceneManifestWriter::Write(build.manifest, stagedPath);
	return products;
}
