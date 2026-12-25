// Writes the skeleton and animation assets of a cooked scene.

#include "WriteOzzArchive.h"

#include "Assets/Public/Cooked/CookedAssets.h"
#include "SceneCooker/Public/CookedSceneBuild.h"

#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>

static std::vector<std::uint8_t> CopyArchiveBytes(ozz::io::MemoryStream& stream)
{
	std::vector<std::uint8_t> bytes(stream.Size());
	stream.Seek(0, ozz::io::Stream::kSet);
	stream.Read(bytes.data(), bytes.size());
	return bytes;
}

void WriteCookedAnimation(const CookedAnimationAssetBuild& asset, const std::filesystem::path& outputPath)
{
	ozz::io::MemoryStream stream;
	ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
	archive << asset.animation;

	const auto archiveBytes = CopyArchiveBytes(stream);
	Assets::WriteAnimation(outputPath, {.durationSeconds = asset.durationSeconds, .targetSkeletonAssetId = asset.targetSkeletonAssetId, .ozzArchive = archiveBytes});
}

void WriteCookedSkeleton(const CookedSkeletonAssetBuild& asset, const std::filesystem::path& outputPath)
{
	ozz::io::MemoryStream stream;
	ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
	archive << asset.evaluation;

	const auto archiveBytes = CopyArchiveBytes(stream);
	Assets::WriteSkeleton(outputPath, {.joints = asset.joints, .ozzArchive = archiveBytes});
}
