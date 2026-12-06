#include "PCH.h"

#include "CookedMeshAssetWriter.h"

#include "CookedMeshAssetBuild.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <cstdint>
#include <limits>

void CookedMeshAssetWriter::Write(const CookedMeshAssetBuild& asset, const std::filesystem::path& outputPath)
{
	constexpr auto countLimit = (std::numeric_limits<std::uint32_t>::max)();
	if (asset.vertices.size() > countLimit || asset.indices.size() > countLimit || asset.skinInfluences.size() > countLimit)
	{
		throw Diagnostics::Error("Mesh stream exceeds the cooked mesh count limit.");
	}

	const Assets::CookedMeshAssetHeader header{
	    .vertexCount = static_cast<std::uint32_t>(asset.vertices.size()),
	    .indexCount = static_cast<std::uint32_t>(asset.indices.size()),
	    .skinInfluenceCount = static_cast<std::uint32_t>(asset.skinInfluences.size()),
	    .assetKind = asset.GetAssetKind()};

	Files::WriteBinaryFile(outputPath, header, asset.vertices, asset.indices, asset.skinInfluences);
}
