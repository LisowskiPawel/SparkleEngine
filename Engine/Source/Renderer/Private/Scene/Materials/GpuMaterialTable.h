#pragma once

#include "Resources/OwnedStructuredBuffer.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"
#include "Scene/Materials/RenderMaterial.h"
#include "Scene/Materials/MaterialTextureTable.h"

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

class MaterialCache;
class RhiBindingSet;

class GpuMaterialTable final
{
public:
	~GpuMaterialTable() noexcept;

	GpuMaterialTable(const GpuMaterialTable&) = delete;
	GpuMaterialTable& operator=(const GpuMaterialTable&) = delete;
	GpuMaterialTable(GpuMaterialTable&&) = delete;
	GpuMaterialTable& operator=(GpuMaterialTable&&) = delete;

	std::span<const RenderMaterial> GetMaterials() const noexcept { return m_materials; }

	const MaterialTextureTable& GetTextureTable() const noexcept { return m_textureTable; }

	GpuSceneBufferView GetMaterialBufferBinding() const noexcept;

	std::uint64_t GetSourceRevision() const noexcept { return m_sourceRevision; }

	std::uint64_t GetTextureRevision() const noexcept { return m_textureRevision; }

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

private:
	friend class MaterialCache;
	GpuMaterialTable(std::uint64_t generation, std::uint64_t sourceRevision, std::uint64_t textureRevision) noexcept;

	std::vector<RenderMaterial> m_materials;
	std::vector<std::unique_ptr<RhiBindingSet>> m_rasterTextureTables;
	OwnedStructuredBuffer m_materialBuffer;
	MaterialTextureTable m_textureTable;
	std::uint64_t m_sourceRevision = 0u;
	std::uint64_t m_textureRevision = 0u;
	std::uint64_t m_generation = 0u;
};
