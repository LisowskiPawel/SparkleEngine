#pragma once

#include "Assets/Public/Cooked/CookedMeshAsset.h"

#include <cstdint>
#include <vector>

struct CookedMeshAssetBuild
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	std::vector<VertexData> vertices;
	std::vector<std::uint32_t> indices;
	std::vector<VertexSkinInfluence> skinInfluences;

	SceneMeshKind GetAssetKind() const noexcept { return skinInfluences.empty() ? SceneMeshKind::Static : SceneMeshKind::Skeletal; }
};
