#pragma once

#include "GameFramework/Public/Rendering/RenderResourceTables.h"

#include <cstdint>
#include <memory>

struct PreparedRenderScene;
class DynamicRhi;
class GpuMaterialTable;
class TextureCache;

class MaterialCache final
{
public:
	MaterialCache(TextureCache& textureCache, DynamicRhi& rhi) noexcept;
	~MaterialCache() noexcept;

	MaterialCache(const MaterialCache&) = delete;
	MaterialCache& operator=(const MaterialCache&) = delete;
	MaterialCache(MaterialCache&&) = delete;
	MaterialCache& operator=(MaterialCache&&) = delete;

	void BuildMaterials(const RenderMaterialTable& materials, std::uint64_t sourceRevision, PreparedRenderScene& preparedScene);
	void Reset() noexcept;

private:
	void Rebuild(const RenderMaterialTable& materials, std::uint64_t sourceRevision, std::uint64_t textureRevision);
	void BuildMaterialBindings(const RenderMaterialTable& materials, GpuMaterialTable& output);
	void PublishMaterialTextureTable(PreparedRenderScene& preparedScene) const noexcept;
	std::uint64_t GetNextGeneration() const noexcept;

	TextureCache& m_textureCache;
	DynamicRhi& m_rhi;
	std::shared_ptr<const GpuMaterialTable> m_currentGeneration;
};
