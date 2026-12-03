#pragma once

#include "World/Resources/AnimationClipResourceStore.h"
#include "GameFramework/Public/Rendering/RenderResourceTables.h"
#include "World/Resources/MaterialVariantResourceStore.h"
#include "World/Resources/SkeletonResourceStore.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

class Mesh;

struct LevelResources final
{
	void LoadMaterials(std::vector<MaterialDesc> materials, std::vector<Assets::CookedAssetId> sources, std::vector<std::filesystem::path> textures);
	MaterialHandle BindMaterial(MaterialHandle localMaterial, std::uint32_t sceneIdentity);
	Assets::CookedAssetId GetMaterialSource(MaterialHandle handle) const noexcept;
	RenderMaterialTable CaptureMaterials(std::uint32_t sceneIdentity) const;
	RenderTextureTable CaptureTextures(std::string_view skyPath, std::uint32_t sceneIdentity) const;

	std::vector<std::shared_ptr<const Mesh>> Meshes;
	ECS::AnimationClipResourceStore AnimationClips;
	MaterialVariantResourceStore MaterialVariants;
	SkeletonResourceStore Skeletons;

private:
	std::vector<MaterialDesc> m_materials;
	std::vector<Assets::CookedAssetId> m_materialSources;
	std::vector<std::filesystem::path> m_texturePaths;
	std::optional<std::uint32_t> m_defaultMaterialIndex;
};
