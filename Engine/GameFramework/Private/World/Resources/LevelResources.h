#pragma once

#include "Animation/SkeletonResource.h"
#include "GameFramework/Public/Rendering/RenderResourceTables.h"
#include "World/Resources/MaterialVariantResourceStore.h"

#include <memory>

struct Mesh;

struct LevelResources final
{
	void LoadMaterials(std::vector<MaterialDesc> materials, std::vector<Assets::CookedAssetId> sources);
	MaterialHandle BindMaterial(MaterialHandle localMaterial, std::uint32_t sceneIdentity);
	Assets::CookedAssetId GetMaterialSource(MaterialHandle handle) const noexcept;
	RenderMaterialTable CaptureMaterials(std::uint32_t sceneIdentity) const;

	std::vector<std::shared_ptr<const Mesh>> Meshes;
	MaterialVariantResourceStore MaterialVariants;
	std::vector<SkeletonResource> Skeletons;
	const SkeletonResource* FindSkeleton(Assets::CookedAssetId assetId) const noexcept;

private:
	std::vector<MaterialDesc> m_materials;
	std::vector<Assets::CookedAssetId> m_materialSources;
};
