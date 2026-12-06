#include "PCH.h"

#include "Skeletons/CookedSkeletonAssetWriter.h"

#include "CookedSceneBuild.h"
#include "WriteOzzArchive.h"

void CookedSkeletonAssetWriter::Write(const CookedSkeletonAssetBuild& asset, const std::filesystem::path& outputPath)
{
	const Assets::CookedSkeletonAssetHeader header{.jointCount = static_cast<std::uint32_t>(asset.joints.size())};
	Files::BinaryFileWriter output(outputPath);
	output.WriteValue(header);
	output.WriteArray(asset.joints);
	WriteOzzArchive(output, asset.evaluation);
	output.Close();
}
