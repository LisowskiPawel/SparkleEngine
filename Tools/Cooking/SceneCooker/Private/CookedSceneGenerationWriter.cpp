#include "CookedSceneGenerationWriter.h"

#include "CookedSceneBuild.h"
#include "CookedMeshAssetWriter.h"
#include "WriteOzzArchive.h"
#include "CookedSceneManifestWriter.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "MaterialCooker.h"

#include <vector>

namespace CookedSceneStaging
{
	static std::filesystem::path StagePath(const std::filesystem::path& outputPath, std::vector<Files::FilePublication>& publication)
	{
		const auto stagedPath = Files::BuildTemporaryPath(outputPath, ".cook-generation");
		Files::CleanupTemporaryFile(stagedPath);
		publication.push_back({stagedPath, outputPath});
		return stagedPath;
	}
}

void CookedSceneGenerationWriter::Stage(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, std::vector<Files::FilePublication>& publication)
{
	Assets::ValidateCookedSceneManifest(build.manifest);
	using CookedSceneStaging::StagePath;
	for (const auto& asset : build.outputs.meshAssets)
	{
		const auto stagedPath = StagePath(Paths::CookedResource(Paths::CookedResourceKind::Mesh, asset.assetId), publication);
		CookedMeshAssetWriter::Write(asset, stagedPath);
	}
	for (const auto& asset : build.outputs.materialAssets)
	{
		const auto stagedPath = StagePath(Paths::CookedResource(Paths::CookedResourceKind::Material, asset.assetId), publication);
		MaterialCooker::WriteMaterialAsset(asset, stagedPath);
	}
	for (const auto& asset : build.outputs.skeletonAssets)
	{
		const auto stagedPath = StagePath(Paths::CookedResource(Paths::CookedResourceKind::Skeleton, asset.assetId), publication);
		WriteCookedSkeleton(asset, stagedPath);
	}
	for (const auto& asset : build.outputs.animationAssets)
	{
		const auto stagedPath = StagePath(Paths::CookedResource(Paths::CookedResourceKind::Animation, asset.assetId), publication);
		WriteCookedAnimation(asset, stagedPath);
	}
	const auto stagedPath = StagePath(Paths::CookedSceneAsset(sceneAsset), publication);
	CookedSceneManifestWriter::Write(build.manifest, stagedPath);
}
