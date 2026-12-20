#include "CookedMeshAssetBuilder.h"

#include "Core/Public/Hash/HashUtils.h"
#include "ToolConsole.h"
#include "Types/ImportedGeometry.h"

#include <algorithm>
#include <format>
#include <string>
#include <utility>

std::vector<CookedMeshAssetBuild> CookedMeshAssetBuilder::BuildMeshAssets(std::span<ImportedMeshPrimitive> primitives, std::string_view sceneAssetId)
{
	const auto total = primitives.size();
	std::vector<CookedMeshAssetBuild> assets;
	assets.reserve(total);

	const auto reportEvery = (total + 9) / 10;
	for (std::size_t primitiveIndex = 0; primitiveIndex < total; ++primitiveIndex)
	{
		auto& primitive = primitives[primitiveIndex];
		const std::string sourceKey = std::string(sceneAssetId) + "#mesh#" + std::to_string(primitiveIndex);
		assets.push_back(
			{
				.assetId = Hash::Fnv1a64(sourceKey),
				.vertices = std::move(primitive.geometry.vertices),
				.indices = std::move(primitive.geometry.indices),
				.skinInfluences = std::move(primitive.geometry.skinInfluences)
			});

		const auto prepared = assets.size();
		if (prepared % reportEvery == 0 || prepared == total)
		{
			auto name = primitive.sourceMeshName;
			std::ranges::replace_if(name, [](unsigned char character) { return character < ' ' || character == 127; }, ' ');
			auto message = std::format("Meshes prepared {}/{} | {} mesh {}.{}", prepared, total, sceneAssetId, primitive.sourceMeshIndex, primitive.sourcePrimitiveIndex);
			if (!name.empty())
			{
				message += " " + name;
			}
			ToolConsole::Progress(message);
		}
	}

	return assets;
}
