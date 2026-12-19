#include "Assets/Public/Cooked/MeshAssetLoader.h"
#include "Assets/Public/Cooked/CookedAssetByteReader.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"

#include <span>
#include <utility>
#include <format>
#include <memory>

namespace Assets
{
	std::optional<std::uint64_t> MeasureCookedMesh(const CookedMeshAssetHeader& header) noexcept
	{
		const bool bSkeletal = header.assetKind == CookedMeshAssetKind::Skeletal;
		const bool bKnownKind = bSkeletal || header.assetKind == CookedMeshAssetKind::Static;
		const bool bMeshHeader = bKnownKind && header.fileHeader.HasMagic(kCookedMeshAssetMagic);
		const bool bGeometryLayout = header.vertexStride == sizeof(CookedMeshVertex) && header.indexStride == sizeof(std::uint32_t);
		const auto skinCount = bSkeletal ? header.vertexCount : 0u;
		const bool bSkinLayout = header.skinInfluenceCount == skinCount && header.skinInfluenceStride == sizeof(CookedMeshSkinInfluence);
		const bool bValidLayout = bGeometryLayout && bSkinLayout;
		if (!bMeshHeader || !bValidLayout)
		{
			return std::nullopt;
		}
		return sizeof(header) + sizeof(CookedMeshVertex) * header.vertexCount + sizeof(std::uint32_t) * header.indexCount + sizeof(CookedMeshSkinInfluence) * skinCount;
	}

	std::shared_ptr<const Mesh> MeshAssetLoader::Decode(std::span<const std::uint8_t> bytes, CookedAssetId assetId, CookedMeshAssetKind expectedKind, CookedAssetAllocationBudget& budget)
	{
		CookedAssetByteReader reader(bytes, budget);
		const auto header = reader.Read<CookedMeshAssetHeader>();
		if (MeasureCookedMesh(header) != bytes.size())
		{
			throw Diagnostics::Error("Cooked mesh layout or length is invalid; recook the asset.");
		}
		if (expectedKind != header.assetKind)
		{
			throw Diagnostics::Error(std::format("Cooked scene mesh asset kind does not match manifest for asset {}", Formatting::FormatHexUInt64(assetId)));
		}

		MeshData geometry;
		geometry.vertices = reader.ReadArray<CookedMeshVertex>(header.vertexCount);
		geometry.indices = reader.ReadArray<std::uint32_t>(header.indexCount);
		auto skin = reader.ReadArray<CookedMeshSkinInfluence>(header.skinInfluenceCount);
		constexpr std::size_t sharedOwnershipAllowance = 64;
		budget.Reserve(sizeof(Mesh) + sharedOwnershipAllowance);
		const auto kind = expectedKind == CookedMeshAssetKind::Skeletal ? SceneMeshKind::Skeletal : SceneMeshKind::Static;
		return std::make_shared<const Mesh>(Mesh{.Geometry = std::move(geometry), .SkinInfluences = std::move(skin), .Kind = kind});
	}
}
