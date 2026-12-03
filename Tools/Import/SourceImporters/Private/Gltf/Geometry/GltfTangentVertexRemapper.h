#pragma once

#include "Types/ImportedGeometry.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

class GltfTangentVertexRemapper final
{
public:
	static void Apply(ImportedMeshGeometry& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents);

private:
	static constexpr float kTangentEqualityTolerance = 1.0e-6f;

	GltfTangentVertexRemapper(ImportedMeshGeometry& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents);

	static bool TangentsMatch(const DirectX::XMFLOAT4& first, const DirectX::XMFLOAT4& second) noexcept;
	void Remap();
	std::uint32_t ResolveVertex(std::size_t cornerIndex);
	void Publish();

	ImportedMeshGeometry& m_geometry;
	std::span<const DirectX::XMFLOAT4> m_cornerTangents;
	std::vector<std::vector<std::uint32_t>> m_variantsBySourceVertex;
	bool m_bHasSkinInfluences = false;
	std::vector<ImportedVertex> m_vertices;
	std::vector<std::uint32_t> m_indices;
	std::vector<ImportedSkinInfluence> m_skinInfluences;
};
