// Stages every file of one cooked scene for an all-or-nothing commit.

#include "SceneCooker/Public/SceneCooker.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/CookedAssets.h"

#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>

using Paths::CookedResourceKind;

static std::filesystem::path StageResource(SparkleTools::StagedFileSet& files, CookedResourceKind kind, Assets::AssetId id)
{
	const std::filesystem::path path = Paths::CookedResource(kind, id);
	return files.StageFile(path).StagedPath;
}

static void StageMeshes(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	const auto& references = build.scene.meshAssetReferences;
	for (std::size_t index = 0; index < references.size(); ++index)
	{
		const ImportedMeshPrimitive& primitive = build.meshPrimitives[index];
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Mesh, references[index].meshAssetId);
		Assets::WriteMesh(stagedPath, primitive.geometry.vertices, primitive.geometry.indices, primitive.skinInfluences);
	}
}

static void StageMaterials(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	const auto& ids = build.scene.materialAssetReferences;
	for (std::size_t index = 0; index < ids.size(); ++index)
	{
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Material, ids[index]);
		Assets::WriteMaterial(stagedPath, build.materials[index]);
	}
}

static std::vector<std::uint8_t> CopyArchiveBytes(ozz::io::MemoryStream& stream)
{
	std::vector<std::uint8_t> bytes(stream.Size());
	stream.Seek(0, ozz::io::Stream::kSet);
	stream.Read(bytes.data(), bytes.size());
	return bytes;
}

static void StageSkeletons(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	for (const CookedSkeletonAssetBuild& asset : build.skeletonAssets)
	{
		ozz::io::MemoryStream stream;
		ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
		archive << asset.evaluation;

		const std::vector<std::uint8_t> archiveBytes = CopyArchiveBytes(stream);
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Skeleton, asset.assetId);
		Assets::WriteSkeleton(stagedPath, {.joints = asset.joints, .ozzArchive = archiveBytes});
	}
}

static void StageAnimations(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	for (const CookedAnimationAssetBuild& asset : build.animationAssets)
	{
		ozz::io::MemoryStream stream;
		ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
		archive << asset.animation;

		const std::vector<std::uint8_t> archiveBytes = CopyArchiveBytes(stream);
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Animation, asset.assetId);
		Assets::WriteAnimation(stagedPath, {.durationSeconds = asset.durationSeconds, .targetSkeletonAssetId = asset.targetSkeletonAssetId, .ozzArchive = archiveBytes});
	}
}

void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, SparkleTools::StagedFileSet& files)
{
	StageMeshes(build, files);
	StageMaterials(build, files);
	StageSkeletons(build, files);
	StageAnimations(build, files);

	const std::filesystem::path scenePath = Paths::CookedSceneAsset(sceneAsset);
	const SparkleTools::StagedFile stagedScene = files.StageFile(scenePath);
	Assets::WriteScene(stagedScene.StagedPath, build.scene);
}
