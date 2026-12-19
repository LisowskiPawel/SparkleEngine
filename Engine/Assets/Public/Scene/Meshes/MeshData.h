#pragma once

#include <DirectXMath.h>
#include <cstdint>
#include <type_traits>
#include <vector>

struct VertexData
{
	DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT2 uv = {0.0f, 0.0f};
	DirectX::XMFLOAT4 color = {1.0f, 1.0f, 1.0f, 1.0f};
	DirectX::XMFLOAT3 normal = {0.0f, 1.0f, 0.0f};
	DirectX::XMFLOAT4 tangent = {1.0f, 0.0f, 0.0f, 1.0f};
};

static_assert(std::is_trivially_copyable_v<VertexData>, "VertexData must be trivially copyable for GPU upload");

struct MeshData
{
	std::vector<VertexData> vertices;
	std::vector<std::uint32_t> indices;

	bool IsValid() const noexcept { return !vertices.empty() && !indices.empty(); }

	std::uint32_t GetVertexCount() const noexcept { return static_cast<std::uint32_t>(vertices.size()); }

	std::uint32_t GetIndexCount() const noexcept { return static_cast<std::uint32_t>(indices.size()); }

	std::size_t GetVertexBufferSize() const noexcept { return vertices.size() * sizeof(VertexData); }

	std::size_t GetIndexBufferSize() const noexcept { return indices.size() * sizeof(std::uint32_t); }
};
