#pragma once

#include <filesystem>

struct CookedMeshAssetBuild;

namespace CookedMeshAssetWriter
{
	void Write(const CookedMeshAssetBuild& asset, const std::filesystem::path& outputPath);
}
