// Describes one mesh: the geometry that is drawn and how a skeleton deforms it.

#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

enum class SceneMeshKind : std::uint32_t
{
	Static = 0,
	Skeletal = 1,
};

struct VertexData
{
	DirectX::XMFLOAT3 ObjectPosition = {0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT2 Uv = {0.0f, 0.0f};
	DirectX::XMFLOAT4 Color = {1.0f, 1.0f, 1.0f, 1.0f};
	DirectX::XMFLOAT3 ObjectVertexNormal = {0.0f, 1.0f, 0.0f};
	DirectX::XMFLOAT4 ObjectTangent = {1.0f, 0.0f, 0.0f, 1.0f};
};

struct VertexSkinInfluence
{
	std::uint16_t JointIndices[8] = {};
	float JointWeights[8] = {};
};

struct MeshData
{
	std::vector<VertexData> Vertices;
	std::vector<std::uint32_t> Indices;

	bool IsValid() const noexcept
	{
		const bool bValid = !Vertices.empty() && !Indices.empty();
		return bValid;
	}

	std::size_t GetVertexBufferSize() const noexcept
	{
		const auto vertexBufferSize = Vertices.size() * sizeof(VertexData);
		return vertexBufferSize;
	}

	std::size_t GetIndexBufferSize() const noexcept
	{
		const auto indexBufferSize = Indices.size() * sizeof(std::uint32_t);
		return indexBufferSize;
	}
};

// A skeletal mesh has one skin influence per vertex; a static mesh has none.
struct Mesh final
{
	MeshData Geometry;
	std::vector<VertexSkinInfluence> SkinInfluences;
	SceneMeshKind Kind = SceneMeshKind::Static;
};
