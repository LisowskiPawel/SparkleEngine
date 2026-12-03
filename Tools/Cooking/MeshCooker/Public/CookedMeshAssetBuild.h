#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedMeshAsset.h"

#include <cstdint>
#include <vector>

struct CookedMeshAssetBuild
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	Assets::CookedMeshAssetKind assetKind = Assets::CookedMeshAssetKind::Static;
	std::vector<Assets::CookedMeshVertex> vertices;
	std::vector<std::uint32_t> indices;
	std::vector<Assets::CookedMeshSkinInfluence> skinInfluences;

	bool IsSkeletal() const noexcept { return assetKind == Assets::CookedMeshAssetKind::Skeletal; }
};
