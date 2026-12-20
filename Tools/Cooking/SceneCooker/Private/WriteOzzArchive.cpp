#include "WriteOzzArchive.h"
#include "CookedSceneBuild.h"
#include "Assets/Public/Cooked/CookedAnimationAsset.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>

class OzzArchiveOutput final : public ozz::io::Stream
{
public:
	explicit OzzArchiveOutput(Files::BinaryFileWriter& output) :
		m_output(output)
	{
	}

	bool opened() const override { return true; }

	std::size_t Read(void*, std::size_t) override { return 0; }

	int Seek(int, Origin) override { return -1; }

	int Tell() const override { return static_cast<int>(m_size); }

	std::size_t Size() const override { return m_size; }

	std::size_t Write(const void* bytes, std::size_t size) override
	{
		m_output.WriteBytes(bytes, size);
		m_size += size;
		return size;
	}

private:
	Files::BinaryFileWriter& m_output;
	std::size_t m_size = 0;
};

template <typename T> static void WriteOzzArchive(Files::BinaryFileWriter& output, const T& asset)
{
	OzzArchiveOutput stream(output);
	ozz::io::OArchive archive(&stream, ozz::kLittleEndian);
	archive << asset;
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
