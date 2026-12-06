#pragma once

#include "CookedMeshAssetBuild.h"

#include <span>
#include <string_view>

struct ImportedMeshPrimitive;

class CookedMeshAssetBuilder final
{
public:
	// Consumes the index buffers of triangle primitives admitted by the source importer.
	static std::vector<CookedMeshAssetBuild> BuildMeshAssets(std::span<ImportedMeshPrimitive> primitives, std::string_view sceneAssetId);
};
