#include "CookedSceneGenerationWriter.h"

#include "CookedSceneBuild.h"
#include "CookedMeshAssetWriter.h"
#include "WriteOzzArchive.h"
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
	const auto stageAssets = [&](const auto& assets, Paths::CookedResourceKind kind, auto write)
	{
		for (const auto& asset : assets)
		{
			write(asset, stage(Paths::CookedResource(kind, asset.assetId)));
		}
	};
	stageAssets(build.outputs.meshAssets, Paths::CookedResourceKind::Mesh, CookedMeshAssetWriter::Write);
	stageAssets(build.outputs.materialAssets, Paths::CookedResourceKind::Material, MaterialCooker::WriteMaterialAsset);
	stageAssets(build.outputs.skeletonAssets, Paths::CookedResourceKind::Skeleton, WriteCookedSkeleton);
	stageAssets(build.outputs.animationAssets, Paths::CookedResourceKind::Animation, WriteCookedAnimation);
	Assets::WriteCookedSceneManifest(stage(Paths::CookedSceneAsset(sceneAsset)), build.manifest);
	return products;
}
