#pragma once

#include <DirectXMath.h>

#include <array>

struct Frustum
{
	inline static constexpr std::size_t kPlaneCount = 6;

	std::array<DirectX::XMFLOAT4, kPlaneCount> planes;

	void ExtractFromViewProjection(const DirectX::XMFLOAT4X4& viewProj) noexcept;
};
