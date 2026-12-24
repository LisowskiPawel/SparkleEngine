#pragma once

#include "Assets/Public/Cooked/CookedAssetCommon.h"
#include "Assets/Public/AssetsAPI.h"

#include "Assets/Public/Scene/Meshes/MeshData.h"
#include "Assets/Public/Scene/Meshes/MeshSkinningData.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"

#include <cstdint>
#include <optional>
#include <type_traits>

namespace Assets
{
	inline constexpr std::uint32_t kCookedMeshAssetMagic = 0x48534B53u;

	struct CookedMeshAssetHeader
	{
		CookedAssetHeader fileHeader{kCookedMeshAssetMagic};
		std::uint32_t vertexCount = 0;
		std::uint32_t indexCount = 0;
		std::uint32_t skinInfluenceCount = 0;
		std::uint32_t vertexStride = sizeof(VertexData);
		std::uint32_t indexStride = sizeof(std::uint32_t);
		std::uint32_t skinInfluenceStride = sizeof(VertexSkinInfluence);
		SceneMeshKind assetKind = SceneMeshKind::Static;
	};

	SPARKLE_ASSETS_API std::optional<std::uint64_t> MeasureCookedMesh(const CookedMeshAssetHeader& header) noexcept;
}

static_assert(sizeof(VertexSkinInfluence) == 48);
static_assert(sizeof(VertexData) == 64);
static_assert(std::is_trivially_copyable_v<Assets::CookedMeshAssetHeader>, "CookedMeshAssetHeader must stay trivially copyable.");
