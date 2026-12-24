#include "WriteOzzArchive.h"
#include "SceneCooker/Public/CookedSceneBuild.h"
#include "Assets/Public/Cooked/CookedAnimationAsset.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>

template <typename T> static void WriteOzzArchive(Files::BinaryFileWriter& output, const T& asset)
{
	ozz::io::MemoryStream stream;
	ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
	archive << asset;
	std::vector<char> bytes(stream.Size());
	stream.Seek(0, ozz::io::Stream::kSet);
	stream.Read(bytes.data(), bytes.size());
	output.WriteArray(bytes);
}

void WriteCookedAnimation(const CookedAnimationAssetBuild& asset, const std::filesystem::path& outputPath)
{
	const Assets::CookedAnimationAssetHeader header{.durationSeconds = asset.durationSeconds, .targetSkeletonAssetId = asset.targetSkeletonAssetId};
	Files::BinaryFileWriter output(outputPath);
	output.WriteValue(header);
	WriteOzzArchive(output, asset.animation);
	output.Close();
}

void WriteCookedSkeleton(const CookedSkeletonAssetBuild& asset, const std::filesystem::path& outputPath)
{
	const Assets::CookedSkeletonAssetHeader header{.jointCount = static_cast<std::uint32_t>(asset.joints.size())};
	Files::BinaryFileWriter output(outputPath);
	output.WriteValue(header);
	output.WriteArray(asset.joints);
	WriteOzzArchive(output, asset.evaluation);
	output.Close();
}
