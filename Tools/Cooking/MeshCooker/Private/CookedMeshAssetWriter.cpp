#include "CookedMeshAssetWriter.h"

#include "Assets/Public/Cooked/CookedMeshAsset.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "Types/ImportedGeometry.h"

#include <limits>

void CookedMeshAssetWriter::Write(const ImportedMeshGeometry& geometry, SceneMeshKind kind, const std::filesystem::path& outputPath)
{
	constexpr auto countLimit = (std::numeric_limits<std::uint32_t>::max)();
	if (geometry.vertices.size() > countLimit || geometry.indices.size() > countLimit || geometry.skinInfluences.size() > countLimit)
	{
		throw Diagnostics::Error("Mesh stream exceeds the cooked mesh count limit.");
	}

	const Assets::CookedMeshAssetHeader header{
		.vertexCount = static_cast<std::uint32_t>(geometry.vertices.size()),
		.indexCount = static_cast<std::uint32_t>(geometry.indices.size()),
		.skinInfluenceCount = static_cast<std::uint32_t>(geometry.skinInfluences.size()),
		.assetKind = kind
	};
	if (!Assets::MeasureCookedMesh(header))
	{
		throw Diagnostics::Error("Mesh streams do not match the cooked geometry layout.");
	}

	Files::WriteBinaryFile(outputPath, header, geometry.vertices, geometry.indices, geometry.skinInfluences);
}
