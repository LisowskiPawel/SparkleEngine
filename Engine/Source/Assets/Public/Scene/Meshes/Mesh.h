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
	DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT2 uv = {0.0f, 0.0f};
	DirectX::XMFLOAT4 color = {1.0f, 1.0f, 1.0f, 1.0f};
	DirectX::XMFLOAT3 normal = {0.0f, 1.0f, 0.0f};
	DirectX::XMFLOAT4 tangent = {1.0f, 0.0f, 0.0f, 1.0f};
};

struct VertexSkinInfluence
{
	std::uint16_t jointIndices[8] = {};
	float jointWeights[8] = {};
};

struct MeshData
{
	std::vector<VertexData> vertices;
	std::vector<std::uint32_t> indices;

	bool IsValid() const noexcept { return !vertices.empty() && !indices.empty(); }

	std::size_t GetVertexBufferSize() const noexcept { return vertices.size() * sizeof(VertexData); }

	std::size_t GetIndexBufferSize() const noexcept { return indices.size() * sizeof(std::uint32_t); }
};

// A skeletal mesh has one skin influence per vertex; a static mesh has none.
struct Mesh final
{
	MeshData Geometry;
	std::vector<VertexSkinInfluence> SkinInfluences;
	SceneMeshKind Kind = SceneMeshKind::Static;
};
