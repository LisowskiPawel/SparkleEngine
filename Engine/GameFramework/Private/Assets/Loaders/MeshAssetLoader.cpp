#include "PCH.h"
#include "Assets/Loaders/MeshAssetLoader.h"
#include "Assets/Cooked/CookedMeshAsset.h"
#include "Assets/Loaders/CookedAssetByteReader.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Scene/Meshes/CookedMesh.h"
#include "Scene/Meshes/SkeletalCookedMesh.h"

#include <span>
#include <vector>
#include <algorithm>
#include <cstring>
#include <iterator>
#include <utility>
#include <format>
#include <memory>

namespace Assets
{

	static void ValidateMeshHeader(const CookedMeshAssetHeader& header)
	{
		const bool bCurrentVertexLayout = header.fileHeader.HasMagic(kCookedMeshAssetMagic) && header.vertexStride == sizeof(CookedMeshVertex);
		if (!bCurrentVertexLayout || header.indexStride != sizeof(std::uint32_t))
		{
			throw Diagnostics::Error("Invalid cooked mesh asset header; recook the asset");
		}
		if (header.assetKind != CookedMeshAssetKind::Static && header.assetKind != CookedMeshAssetKind::Skeletal)
		{
			throw Diagnostics::Error("Invalid cooked mesh asset kind");
		}
	}

	static void ValidateSkinStream(const CookedMeshAssetHeader& header)
	{
		const bool bSkeletal = header.assetKind == CookedMeshAssetKind::Skeletal;
		const auto expectedCount = bSkeletal ? header.vertexCount : 0u;
		const bool bValidCount = header.skinInfluenceCount == expectedCount;
		if (!bValidCount || header.skinInfluenceStride != sizeof(CookedMeshSkinInfluence))
		{
			throw Diagnostics::Error("Invalid cooked mesh skin influence stream");
		}
	}

	static MeshData DecodeGeometry(CookedAssetByteReader& reader, const CookedMeshAssetHeader& header, CookedAssetAllocationBudget& budget)
	{
		const auto vertices = reader.ReadArrayBytes<CookedMeshVertex>(header.vertexCount);
		MeshData geometry;
		budget.ReserveArray<VertexData>(header.vertexCount);
		geometry.vertices.resize(header.vertexCount);
		for (std::size_t index = 0; index < geometry.vertices.size(); ++index)
		{
			CookedMeshVertex vertex;
			std::memcpy(&vertex, vertices.data() + index * sizeof(vertex), sizeof(vertex));
			geometry.vertices[index] = VertexData(vertex.position, vertex.uv, vertex.color, vertex.normal, vertex.tangent);
		}
		geometry.indices = reader.ReadArray<std::uint32_t>(header.indexCount);
		return geometry;
	}

	static std::vector<VertexSkinInfluence> DecodeSkinInfluences(std::span<const std::uint8_t> records, std::uint32_t count, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<VertexSkinInfluence>(count);
		std::vector<VertexSkinInfluence> influences(count);
		for (std::size_t index = 0; index < influences.size(); ++index)
		{
			CookedMeshSkinInfluence record;
			std::memcpy(&record, records.data() + index * sizeof(record), sizeof(record));
			std::copy(std::begin(record.jointIndices), std::end(record.jointIndices), std::begin(influences[index].jointIndices));
			std::copy(std::begin(record.jointWeights), std::end(record.jointWeights), std::begin(influences[index].jointWeights));
		}
		return influences;
	}

	std::shared_ptr<const Mesh> MeshAssetLoader::Decode(std::span<const std::uint8_t> bytes, CookedAssetId assetId, CookedMeshAssetKind expectedKind, CookedAssetAllocationBudget& budget)
	{
		CookedAssetByteReader reader(bytes, budget);
		const auto header = reader.Read<CookedMeshAssetHeader>();
		ValidateMeshHeader(header);
		ValidateSkinStream(header);

		MeshData geometry = DecodeGeometry(reader, header, budget);
		const auto skin = reader.ReadArrayBytes<CookedMeshSkinInfluence>(header.skinInfluenceCount);
		if (reader.GetRemainingByteCount() != 0)
		{
			throw Diagnostics::Error("Cooked mesh asset contains unexpected trailing bytes");
		}

		if (expectedKind != header.assetKind)
		{
			throw Diagnostics::Error(std::format("Cooked scene mesh asset kind does not match manifest for asset {}", Formatting::FormatHexUInt64(assetId)));
		}

		// Bound the shared allocation's object and control-block storage during decoding.
		constexpr std::size_t sharedOwnershipAllowance = 64;
		if (header.assetKind == CookedMeshAssetKind::Skeletal)
		{
			auto skinInfluences = DecodeSkinInfluences(skin, header.skinInfluenceCount, budget);
			SkeletalMeshData mesh{std::move(geometry), std::move(skinInfluences)};
			budget.Reserve(sizeof(SkeletalCookedMesh) + sharedOwnershipAllowance);
			return std::make_shared<SkeletalCookedMesh>(std::move(mesh), assetId);
		}

		budget.Reserve(sizeof(CookedMesh) + sharedOwnershipAllowance);
		return std::make_shared<CookedMesh>(std::move(geometry), assetId);
	}
}
