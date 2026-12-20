#include "World/Resources/LevelResources.h"

#include <algorithm>
#include <utility>

void LevelResources::LoadMaterials(std::vector<MaterialDesc> materials, std::vector<Assets::CookedAssetId> sources)
{
	m_materials = std::move(materials);
	m_materialSources = std::move(sources);
}

MaterialHandle LevelResources::BindMaterial(MaterialHandle localMaterial, std::uint32_t sceneIdentity)
{
	if (localMaterial.IsValid())
	{
		return MaterialHandle(localMaterial.GetIndex(), sceneIdentity);
	}
	// The fallback occupies the slot after all cooked materials.
	const auto fallback = static_cast<std::uint32_t>(m_materialSources.size());
	if (m_materials.size() == fallback)
	{
		m_materials.emplace_back();
	}
	return MaterialHandle(fallback, sceneIdentity);
}

Assets::CookedAssetId LevelResources::GetMaterialSource(MaterialHandle handle) const noexcept
{
	const auto index = handle.GetIndex();
	return index < m_materialSources.size() ? m_materialSources[index] : Assets::InvalidCookedAssetId;
}

RenderMaterialTable LevelResources::TakeRenderMaterials(std::uint32_t sceneIdentity) noexcept
{
	return {.Values = std::move(m_materials), .Generation = sceneIdentity};
}

const SkeletonResource* LevelResources::FindSkeleton(Assets::CookedAssetId assetId) const noexcept
{
	const auto found = std::ranges::find(Skeletons, assetId, &SkeletonResource::assetId);
	return found == Skeletons.end() ? nullptr : &*found;
}
