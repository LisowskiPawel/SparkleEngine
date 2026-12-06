#include "PCH.h"

#include "Animations/CookedAnimationAssetWriter.h"

#include "CookedSceneBuild.h"
#include "WriteOzzArchive.h"

void CookedAnimationAssetWriter::Write(const CookedAnimationAssetBuild& asset, const std::filesystem::path& outputPath)
{
	const Assets::CookedAnimationAssetHeader header{.durationSeconds = asset.durationSeconds, .targetSkeletonAssetId = asset.targetSkeletonAssetId};
	Files::BinaryFileWriter output(outputPath);
	output.WriteValue(header);
	WriteOzzArchive(output, asset.animation);
	output.Close();
}
