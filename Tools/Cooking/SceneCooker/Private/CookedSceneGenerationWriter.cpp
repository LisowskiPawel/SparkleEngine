// Stages every cooked file of one built scene into a staged file set.

#include "SceneCooker/Public/CookedSceneGenerationWriter.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Core/Public/Diagnostics/Error.h"
#include "SceneCooker/Public/CookedSceneBuild.h"
#include "WriteOzzArchive.h"

static std::filesystem::path StageResource(Files::StagedFileSet& files, Paths::CookedResourceKind kind, Assets::AssetId id)
{
	const auto path = Paths::CookedResource(kind, id);
	return files.StageFile(path).StagedPath;
}

static void StageMeshes(const CookedSceneBuild& build, Files::StagedFileSet& files)
{
	const auto& references = build.scene.meshAssetReferences;
	if (build.meshPrimitives.size() != references.size())
	{
		throw Diagnostics::Error("Cooked scene mesh references do not match its prepared primitives.");
	}

	for (std::size_t index = 0; index < references.size(); ++index)
	{
		const auto& geometry = build.meshPrimitives[index].geometry;
		const auto stagedPath = StageResource(files, Paths::CookedResourceKind::Mesh, references[index].meshAssetId);
		Assets::WriteMesh(stagedPath, geometry.vertices, geometry.indices, geometry.skinInfluences);
	}
}

static void StageMaterials(const CookedSceneBuild& build, Files::StagedFileSet& files)
{
	const auto& ids = build.scene.materialAssetReferences;
	if (build.materials.size() != ids.size())
	{
		throw Diagnostics::Error("Cooked scene material references do not match its prepared materials.");
	}

	for (std::size_t index = 0; index < ids.size(); ++index)
	{
		const auto stagedPath = StageResource(files, Paths::CookedResourceKind::Material, ids[index]);
		Assets::WriteMaterial(stagedPath, build.materials[index]);
	}
}

static void StageSkeletons(const CookedSceneBuild& build, Files::StagedFileSet& files)
{
	for (const CookedSkeletonAssetBuild& asset : build.skeletonAssets)
	{
		const auto stagedPath = StageResource(files, Paths::CookedResourceKind::Skeleton, asset.assetId);
		WriteCookedSkeleton(asset, stagedPath);
	}
}

static void StageAnimations(const CookedSceneBuild& build, Files::StagedFileSet& files)
{
	for (const CookedAnimationAssetBuild& asset : build.animationAssets)
	{
		const auto stagedPath = StageResource(files, Paths::CookedResourceKind::Animation, asset.assetId);
		WriteCookedAnimation(asset, stagedPath);
	}
}

void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::StagedFileSet& files)
{
	StageMeshes(build, files);
	StageMaterials(build, files);
	StageSkeletons(build, files);
	StageAnimations(build, files);

	const auto scenePath = Paths::CookedSceneAsset(sceneAsset);
	const auto stagedScene = files.StageFile(scenePath);
	Assets::WriteScene(stagedScene.StagedPath, build.scene);
}
