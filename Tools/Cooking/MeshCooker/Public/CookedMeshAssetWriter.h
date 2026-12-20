#pragma once

#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"

#include <filesystem>

struct ImportedMeshGeometry;

namespace CookedMeshAssetWriter
{
	void Write(const ImportedMeshGeometry& geometry, SceneMeshKind kind, const std::filesystem::path& outputPath);
}
