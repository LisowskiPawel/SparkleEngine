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
	auto stageResource = files.StageFile(path).StagedPath;
	return stageResource;
}

static void StageMeshes(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	const auto& references = build.Scene.MeshAssetReferences;
	for (std::size_t index = 0; index < references.size(); ++index)
	{
		const ImportedMeshPrimitive& primitive = build.MeshPrimitives[index];
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Mesh, references[index].MeshAssetId);
		Assets::WriteMesh(stagedPath, primitive.Geometry.Vertices, primitive.Geometry.Indices, primitive.SkinInfluences);
	}
}

static void StageMaterials(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	const auto& ids = build.Scene.MaterialAssetReferences;
	for (std::size_t index = 0; index < ids.size(); ++index)
	{
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Material, ids[index]);
		Assets::WriteMaterial(stagedPath, build.Materials[index]);
	}
}

static std::vector<std::uint8_t> CopyArchiveBytes(ozz::io::MemoryStream& stream)
{
	std::vector<std::uint8_t> bytes(stream.Size());
	stream.Seek(0, ozz::io::Stream::kSet);
	auto* const bytesData = bytes.data();
	const auto byteCount = bytes.size();
	stream.Read(bytesData, byteCount);
	return bytes;
}

static void StageSkeletons(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	for (const CookedSkeletonAssetBuild& asset : build.SkeletonAssets)
	{
		ozz::io::MemoryStream stream;
		ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
		archive << asset.Evaluation;

		const std::vector<std::uint8_t> archiveBytes = CopyArchiveBytes(stream);
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Skeleton, asset.AssetId);
		Assets::WriteSkeleton(stagedPath, {.Joints = asset.Joints, .OzzArchive = archiveBytes});
	}
}

static void StageAnimations(const CookedSceneBuild& build, SparkleTools::StagedFileSet& files)
{
	for (const CookedAnimationAssetBuild& asset : build.AnimationAssets)
	{
		ozz::io::MemoryStream stream;
		ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
		archive << asset.Animation;

		const std::vector<std::uint8_t> archiveBytes = CopyArchiveBytes(stream);
		const std::filesystem::path stagedPath = StageResource(files, CookedResourceKind::Animation, asset.AssetId);
		Assets::WriteAnimation(stagedPath, {.DurationSeconds = asset.DurationSeconds, .TargetSkeletonAssetId = asset.TargetSkeletonAssetId, .OzzArchive = archiveBytes});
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
	Assets::WriteScene(stagedScene.StagedPath, build.Scene);
}
