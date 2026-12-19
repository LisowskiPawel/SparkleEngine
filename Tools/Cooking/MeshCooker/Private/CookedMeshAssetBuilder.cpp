#include "CookedMeshAssetBuilder.h"

#include "Core/Public/Hash/HashUtils.h"
#include "ToolConsole.h"
#include "Types/ImportedGeometry.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <string>
#include <type_traits>
#include <utility>

static Assets::CookedMeshSkinInfluence ConvertSkinInfluence(const ImportedSkinInfluence& skinInfluence) noexcept
{
	Assets::CookedMeshSkinInfluence record;
	static_assert(std::is_same_v<decltype(record.jointIndices), decltype(skinInfluence.jointIndices)>);
	static_assert(std::is_same_v<decltype(record.jointWeights), decltype(skinInfluence.jointWeights)>);
	std::ranges::copy(skinInfluence.jointIndices, record.jointIndices);
	std::ranges::copy(skinInfluence.jointWeights, record.jointWeights);
	return record;
}

static CookedMeshAssetBuild ConvertMeshGeometry(ImportedMeshGeometry& geometry, Assets::CookedAssetId assetId)
{
	CookedMeshAssetBuild asset;
	asset.assetId = assetId;
	asset.vertices.reserve(geometry.vertices.size());
	asset.skinInfluences.reserve(geometry.skinInfluences.size());

	for (const ImportedVertex& vertex : geometry.vertices)
	{
		asset.vertices.push_back(Assets::CookedMeshVertex{.position = vertex.position, .uv = vertex.uv, .color = vertex.color, .normal = vertex.normal, .tangent = vertex.tangent});
	}
	for (const ImportedSkinInfluence& skinInfluence : geometry.skinInfluences)
	{
		asset.skinInfluences.push_back(ConvertSkinInfluence(skinInfluence));
	}
	asset.indices = std::move(geometry.indices);
	return asset;
}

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
		assets.push_back(ConvertMeshGeometry(primitive.geometry, Hash::Fnv1a64(sourceKey)));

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
