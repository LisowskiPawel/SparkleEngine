#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"
#include "GameFramework/Public/GameFrameworkAPI.h"

#include <compare>
#include <cstdint>
#include <limits>
#include <memory>

class Mesh;

class RenderSkeletonAssetHandle final
{
public:
	constexpr RenderSkeletonAssetHandle() noexcept = default;

	constexpr explicit RenderSkeletonAssetHandle(Assets::CookedAssetId assetId) noexcept :
	    m_assetId(assetId)
	{
	}

	constexpr bool IsValid() const noexcept { return m_assetId != Assets::InvalidCookedAssetId; }

	constexpr Assets::CookedAssetId GetAssetId() const noexcept { return m_assetId; }

	constexpr auto operator<=>(const RenderSkeletonAssetHandle&) const noexcept = default;

private:
	Assets::CookedAssetId m_assetId = Assets::InvalidCookedAssetId;
};

class RenderAnimationAssetHandle final
{
public:
	constexpr RenderAnimationAssetHandle() noexcept = default;

	explicit constexpr RenderAnimationAssetHandle(Assets::CookedAssetId assetId) noexcept :
	    m_assetId(assetId)
	{
	}

	constexpr bool IsValid() const noexcept { return m_assetId != Assets::InvalidCookedAssetId; }

private:
	Assets::CookedAssetId m_assetId = Assets::InvalidCookedAssetId;
};

struct RenderTextureAssetHandle final
{
	std::uint32_t Index = (std::numeric_limits<std::uint32_t>::max)();

	constexpr bool IsValid() const noexcept { return Index != (std::numeric_limits<std::uint32_t>::max)(); }

	constexpr auto operator<=>(const RenderTextureAssetHandle&) const noexcept = default;
};

class SPARKLE_ENGINE_API ImmutableRenderMeshHandle final
{
public:
	ImmutableRenderMeshHandle() noexcept = default;

	ImmutableRenderMeshHandle(Assets::CookedAssetId assetId, std::uint32_t generation, std::shared_ptr<const Mesh> resource) noexcept;
	bool IsValid() const noexcept;

	Assets::CookedAssetId GetAssetId() const noexcept { return m_assetId; }

	std::uint32_t GetGeneration() const noexcept { return m_generation; }

	const std::shared_ptr<const Mesh>& GetResource() const noexcept { return m_resource; }

	bool RefersToSameResource(const ImmutableRenderMeshHandle& other) const noexcept;

private:
	Assets::CookedAssetId m_assetId = Assets::InvalidCookedAssetId;

	std::uint32_t m_generation = 0;
	std::shared_ptr<const Mesh> m_resource;
};
