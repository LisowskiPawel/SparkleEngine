#pragma once

#include "Assets/Public/Cooked/CookedAssetCommon.h"
#include "GameFramework/Public/Rendering/RenderResourceTables.h"
#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"

#include <memory>

struct Mesh;

struct LevelResources final
{
	void LoadMaterials(std::vector<MaterialDesc> materials, std::vector<Assets::CookedAssetId> sources);
	MaterialHandle BindMaterial(MaterialHandle localMaterial, std::uint32_t sceneIdentity);
	Assets::CookedAssetId GetMaterialSource(MaterialHandle handle) const noexcept;
	RenderMaterialTable TakeRenderMaterials(std::uint32_t sceneIdentity) noexcept;

	std::vector<std::shared_ptr<const Mesh>> Meshes;

private:
	std::vector<MaterialDesc> m_materials;
	std::vector<Assets::CookedAssetId> m_materialSources;
};
