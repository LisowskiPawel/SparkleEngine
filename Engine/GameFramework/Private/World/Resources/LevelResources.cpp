#include "World/Resources/LevelResources.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <algorithm>
#include <utility>

void LevelResources::LoadMaterials(std::vector<MaterialDesc> materials, std::vector<Assets::CookedAssetId> sources, std::vector<std::filesystem::path> textures)
{
	m_materials = std::move(materials);
	m_materialSources = std::move(sources);
	m_texturePaths = std::move(textures);
}

MaterialHandle LevelResources::BindMaterial(MaterialHandle localMaterial, std::uint32_t sceneIdentity)
{
	if (localMaterial.IsValid())
	{
		return MaterialHandle(localMaterial.GetIndex(), sceneIdentity);
	}
	if (!m_defaultMaterialIndex)
	{
		m_defaultMaterialIndex = static_cast<std::uint32_t>(m_materials.size());
		m_materials.emplace_back();
	}
	return MaterialHandle(*m_defaultMaterialIndex, sceneIdentity);
}

Assets::CookedAssetId LevelResources::GetMaterialSource(MaterialHandle handle) const noexcept
{
	return handle.GetIndex() == m_defaultMaterialIndex ? Assets::InvalidCookedAssetId : m_materialSources[handle.GetIndex()];
}

RenderMaterialTable LevelResources::CaptureMaterials(std::uint32_t sceneIdentity) const
{
	return {.Values = m_materials, .Generation = sceneIdentity};
}

RenderTextureTable LevelResources::CaptureTextures(std::string_view skyPath, std::uint32_t sceneIdentity) const
{
	RenderTextureTable table;
	table.Generation = sceneIdentity;
	table.Assets.reserve(m_texturePaths.size() + !skyPath.empty());
	for (const auto& path : m_texturePaths)
	{
		table.Assets.push_back({RenderTextureAssetHandle{static_cast<std::uint32_t>(table.Assets.size())}, path});
	}
	if (!skyPath.empty())
	{
		const std::filesystem::path reference(skyPath);
		auto path = Filesystem::ResolveCookedTexturePath(reference).value_or(reference.lexically_normal());
		if (std::ranges::find(m_texturePaths, path) == m_texturePaths.end())
		{
			table.Assets.push_back({RenderTextureAssetHandle{static_cast<std::uint32_t>(table.Assets.size())}, std::move(path)});
		}
	}
	return table;
}

const SkeletonResource* LevelResources::FindSkeleton(Assets::CookedAssetId assetId) const noexcept
{
	const auto found = std::ranges::find(Skeletons, assetId, &SkeletonResource::assetId);
	return found == Skeletons.end() ? nullptr : &*found;
}
