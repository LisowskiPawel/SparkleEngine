// Identifies one immutable mesh resource the renderer may share across frames.

#pragma once

#include "Assets/Public/AssetId.h"
#include "GameFramework/Public/GameFrameworkAPI.h"

#include <cstdint>
#include <memory>

struct Mesh;

class SPARKLE_GAMEFRAMEWORK_API ImmutableRenderMeshHandle final
{
public:
	ImmutableRenderMeshHandle() noexcept = default;

	ImmutableRenderMeshHandle(Assets::AssetId assetId, std::uint32_t generation, std::shared_ptr<const Mesh> resource) noexcept;
	bool IsValid() const noexcept;

	Assets::AssetId GetAssetId() const noexcept { return m_assetId; }

	std::uint32_t GetGeneration() const noexcept { return m_generation; }

	const std::shared_ptr<const Mesh>& GetResource() const noexcept { return m_resource; }

private:
	Assets::AssetId m_assetId = Assets::InvalidAssetId;

	std::uint32_t m_generation = 0;
	std::shared_ptr<const Mesh> m_resource;
};
