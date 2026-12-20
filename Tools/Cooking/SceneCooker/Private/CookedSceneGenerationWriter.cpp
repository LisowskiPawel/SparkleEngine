#include "CookedSceneGenerationWriter.h"

#include "CookedSceneBuild.h"
#include "CookedMeshAssetWriter.h"
#include "WriteOzzArchive.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "MaterialCooker.h"

#include <vector>

std::vector<Files::FilePublication> CookedSceneGenerationWriter::Stage(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::FileSetPublisher& publisher)
{
	Assets::ValidateCookedSceneManifest(build.manifest);
	const auto& meshes = build.outputs.meshPrimitives;
	const auto& references = build.manifest.meshAssetReferences;
	if (meshes.size() != references.size())
	{
		throw Diagnostics::Error("Cooked scene mesh references do not match its prepared primitives.");
	}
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
	for (std::size_t index = 0; index < meshes.size(); ++index)
	{
		const auto& reference = references[index];
		const auto& output = stage(Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId));
		CookedMeshAssetWriter::Write(meshes[index].geometry, reference.meshAssetKind, output);
	}
	stageAssets(build.outputs.materialAssets, Paths::CookedResourceKind::Material, MaterialCooker::WriteMaterialAsset);
	stageAssets(build.outputs.skeletonAssets, Paths::CookedResourceKind::Skeleton, WriteCookedSkeleton);
	stageAssets(build.outputs.animationAssets, Paths::CookedResourceKind::Animation, WriteCookedAnimation);
	Assets::WriteCookedSceneManifest(stage(Paths::CookedSceneAsset(sceneAsset)), build.manifest);
	return products;
}
