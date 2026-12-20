#include "PCH.h"

#include "Gltf/Geometry/GltfTangentVertexRemapper.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Types/ImportedGeometry.h"

#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

namespace GltfTangentVertexRemapper
{
	static bool TangentsMatch(const DirectX::XMFLOAT4& first, const DirectX::XMFLOAT4& second) noexcept
	{
		constexpr float tolerance = 1.0e-6f;
		return first.w == second.w && std::abs(first.x - second.x) <= tolerance && std::abs(first.y - second.y) <= tolerance && std::abs(first.z - second.z) <= tolerance;
	}

	void Apply(ImportedMeshGeometry& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents)
	{
		if (cornerTangents.size() != geometry.indices.size())
		{
			throw Diagnostics::Error("Generated glTF tangent frames do not match the geometry index stream.");
		}
		const bool bSkinned = geometry.HasSkinInfluences();
		if (bSkinned && geometry.skinInfluences.size() != geometry.vertices.size())
		{
			throw Diagnostics::Error("Cannot remap incomplete glTF skin influences across tangent seams.");
		}

		ImportedMeshGeometry remapped;
		remapped.vertices.reserve(cornerTangents.size());
		remapped.indices.reserve(cornerTangents.size());
		if (bSkinned)
		{
			remapped.skinInfluences.reserve(cornerTangents.size());
		}
		std::vector<std::vector<std::uint32_t>> variantsBySourceVertex(geometry.vertices.size());
		for (std::size_t corner = 0; corner < cornerTangents.size(); ++corner)
		{
			const auto sourceIndex = geometry.indices[corner];
			auto& variants = variantsBySourceVertex[sourceIndex];
			const auto& tangent = cornerTangents[corner];
			const auto match = std::ranges::find_if(variants, [&](std::uint32_t index) { return TangentsMatch(remapped.vertices[index].tangent, tangent); });
			if (match != variants.end())
			{
				remapped.indices.push_back(*match);
				continue;
			}
			if (remapped.vertices.size() >= (std::numeric_limits<std::uint32_t>::max)())
			{
				throw Diagnostics::Error("Tangent seam splitting exceeds the engine vertex-index range.");
			}
			const auto index = static_cast<std::uint32_t>(remapped.vertices.size());
			auto vertex = geometry.vertices[sourceIndex];
			vertex.tangent = tangent;
			remapped.vertices.push_back(vertex);
			if (bSkinned)
			{
				remapped.skinInfluences.push_back(geometry.skinInfluences[sourceIndex]);
			}
			variants.push_back(index);
			remapped.indices.push_back(index);
		}
		geometry = std::move(remapped);
	}
}
