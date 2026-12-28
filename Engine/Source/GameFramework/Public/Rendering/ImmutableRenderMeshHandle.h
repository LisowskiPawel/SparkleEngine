// Identifies one immutable mesh resource the renderer may share across frames.

#pragma once

#include "Assets/Public/AssetId.h"

#include <cstdint>
#include <memory>
#include <utility>

struct Mesh;

class ImmutableRenderMeshHandle final
{
public:
	ImmutableRenderMeshHandle() noexcept = default;

	ImmutableRenderMeshHandle(Assets::AssetId assetId, std::uint32_t generation, std::shared_ptr<const Mesh> resource) noexcept :
		m_assetId(assetId),
		m_generation(generation),
		m_resource(std::move(resource))
	{
	}

	bool IsValid() const noexcept
	{
		const bool bHasIdentity = m_assetId != Assets::InvalidAssetId && m_generation != 0;
		const bool bValid = bHasIdentity && m_resource != nullptr;
		return bValid;
	}

	Assets::AssetId GetAssetId() const noexcept { return m_assetId; }

	std::uint32_t GetGeneration() const noexcept { return m_generation; }

	const std::shared_ptr<const Mesh>& GetResource() const noexcept { return m_resource; }

private:
	Assets::AssetId m_assetId = Assets::InvalidAssetId;
	std::uint32_t m_generation = 0;
	std::shared_ptr<const Mesh> m_resource;
};
