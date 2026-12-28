// The scene's materials as the GPU holds them: the rows the shaders read and the textures each row binds.

#pragma once

#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "RHI/Public/Bindings/RhiBindingSet.h"
#include "Resources/OwnedStructuredBuffer.h"

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

class DynamicRhi;
class TextureCache;
struct RenderMaterialTable;

// What becomes of the light that enters a surface. It decides which pass draws the surface and which rays can hit it.
enum class MaterialTransparency : std::uint8_t
{
	Opaque,
	// Bounds a solid body that bends the light entering it.
	SolidGlass,
	// Lets what lies behind it through and bends no light: partial coverage or a thin wall.
	Blended
};

// What draw and trace passes decide from on the CPU, one per material row.
struct RenderMaterial final
{
	AlphaMode alphaMode = AlphaMode::Opaque;
	MaterialTransparency transparency = MaterialTransparency::Opaque;
	bool bDoubleSided = false;
	bool bEmissive = false;
	RhiDescriptorTableHandle rasterTextureTable = {};
};

class GpuMaterialTable final
{
public:
	GpuMaterialTable(const RenderMaterialTable& materials, const TextureCache& textures, DynamicRhi& dynamicRhi);

	GpuMaterialTable(const GpuMaterialTable&) = delete;
	GpuMaterialTable& operator=(const GpuMaterialTable&) = delete;

	std::span<const RenderMaterial> GetMaterials() const noexcept { return m_materials; }

	// Every texture the materials use, which traced rays index by material.
	RhiDescriptorTableHandle GetTextureTable() const noexcept { return m_textureTable->GetTableBinding(); }

	const StructuredBufferView& GetMaterialBufferView() const noexcept { return m_materialBuffer.GetView(); }

	// The state of the texture cache this table was built from.
	std::uint64_t GetTextureBindingRevision() const noexcept { return m_textureBindingRevision; }

private:
	std::vector<RenderMaterial> m_materials;
	std::vector<std::unique_ptr<RhiBindingSet>> m_rasterTextureTables;
	OwnedStructuredBuffer m_materialBuffer;
	std::unique_ptr<RhiBindingSet> m_textureTable;
	std::uint64_t m_textureBindingRevision = 0u;
};
