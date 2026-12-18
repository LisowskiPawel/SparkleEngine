#include "PCH.h"

#include "GameFramework/Public/Rendering/RenderAssetHandles.h"

#include <utility>

ImmutableRenderMeshHandle::ImmutableRenderMeshHandle(Assets::CookedAssetId assetId, std::uint32_t generation, std::shared_ptr<const Mesh> resource) noexcept :
    m_assetId(assetId),
    m_generation(generation),
    m_resource(std::move(resource))
{
}

bool ImmutableRenderMeshHandle::IsValid() const noexcept
{
	return m_assetId != Assets::InvalidCookedAssetId && m_generation != 0 && m_resource != nullptr;
}
