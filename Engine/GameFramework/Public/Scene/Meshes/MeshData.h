#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"

#include <DirectXMath.h>
#include <cstddef>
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

	constexpr VertexData() noexcept = default;

	constexpr VertexData(const DirectX::XMFLOAT3& pos, const DirectX::XMFLOAT2& tex, const DirectX::XMFLOAT4& col, const DirectX::XMFLOAT3& norm, const DirectX::XMFLOAT4& tan) noexcept :
	    position(pos),
	    uv(tex),
	    color(col),
	    normal(norm),
	    tangent(tan)
	{
	}

	constexpr explicit VertexData(const DirectX::XMFLOAT3& pos) noexcept :
	    position(pos)
	{
	}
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

	const VertexData* GetVertexData() const noexcept { return vertices.data(); }

	const std::uint32_t* GetIndexData() const noexcept { return indices.data(); }

	void Clear() noexcept
	{
		vertices.clear();
		indices.clear();
	}

	void Reserve(std::uint32_t vertexCount, std::uint32_t indexCount)
	{
		vertices.reserve(vertexCount);
		indices.reserve(indexCount);
	}
};
