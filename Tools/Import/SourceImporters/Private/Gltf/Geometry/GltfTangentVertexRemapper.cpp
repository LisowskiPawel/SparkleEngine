#include "PCH.h"

#include "Gltf/Geometry/GltfTangentVertexRemapper.h"

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

void GltfTangentVertexRemapper::Apply(ImportedMeshGeometry& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents)
{
	GltfTangentVertexRemapper remapper(geometry, cornerTangents);
	remapper.Remap();
	remapper.Publish();
}

GltfTangentVertexRemapper::GltfTangentVertexRemapper(ImportedMeshGeometry& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents) :
    m_geometry(geometry),
    m_cornerTangents(cornerTangents),
    m_variantsBySourceVertex(geometry.vertices.size()),
    m_bHasSkinInfluences(geometry.HasSkinInfluences())
{
	if (cornerTangents.size() != geometry.indices.size())
	{
		throw Diagnostics::Error("Generated glTF tangent frames do not match the geometry index stream.");
	}
	if (m_bHasSkinInfluences && geometry.skinInfluences.size() != geometry.vertices.size())
	{
		throw Diagnostics::Error("Cannot remap incomplete glTF skin influences across tangent seams.");
	}

	m_vertices.reserve(geometry.indices.size());
	m_indices.reserve(geometry.indices.size());
	if (m_bHasSkinInfluences)
	{
		m_skinInfluences.reserve(geometry.indices.size());
	}
}

bool GltfTangentVertexRemapper::TangentsMatch(const DirectX::XMFLOAT4& first, const DirectX::XMFLOAT4& second) noexcept
{
	return first.w == second.w && std::abs(first.x - second.x) <= kTangentEqualityTolerance && std::abs(first.y - second.y) <= kTangentEqualityTolerance
	    && std::abs(first.z - second.z) <= kTangentEqualityTolerance;
}

void GltfTangentVertexRemapper::Remap()
{
	for (std::size_t cornerIndex = 0; cornerIndex < m_geometry.indices.size(); ++cornerIndex)
	{
		m_indices.push_back(ResolveVertex(cornerIndex));
	}
}

std::uint32_t GltfTangentVertexRemapper::ResolveVertex(std::size_t cornerIndex)
{
	const std::uint32_t sourceVertexIndex = m_geometry.indices[cornerIndex];
	std::vector<std::uint32_t>& variants = m_variantsBySourceVertex[sourceVertexIndex];
	const auto matchingVariant = std::find_if(
	    variants.begin(),
	    variants.end(),
	    [this, cornerIndex](std::uint32_t remappedVertexIndex) { return TangentsMatch(m_vertices[remappedVertexIndex].tangent, m_cornerTangents[cornerIndex]); });
	if (matchingVariant != variants.end())
	{
		return *matchingVariant;
	}

	if (m_vertices.size() >= static_cast<std::size_t>((std::numeric_limits<std::uint32_t>::max)()))
	{
		throw Diagnostics::Error("Tangent seam splitting exceeds the engine vertex-index range.");
	}
	const std::uint32_t remappedVertexIndex = static_cast<std::uint32_t>(m_vertices.size());
	ImportedVertex vertex = m_geometry.vertices[sourceVertexIndex];
	vertex.tangent = m_cornerTangents[cornerIndex];
	m_vertices.push_back(vertex);
	if (m_bHasSkinInfluences)
	{
		m_skinInfluences.push_back(m_geometry.skinInfluences[sourceVertexIndex]);
	}
	variants.push_back(remappedVertexIndex);
	return remappedVertexIndex;
}

void GltfTangentVertexRemapper::Publish()
{
	m_geometry.vertices = std::move(m_vertices);
	m_geometry.indices = std::move(m_indices);
	m_geometry.skinInfluences = std::move(m_skinInfluences);
}
