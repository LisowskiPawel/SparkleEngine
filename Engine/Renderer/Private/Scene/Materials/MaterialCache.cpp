#include "PCH.h"

#include "Scene/Materials/MaterialCache.h"

#include "Scene/Materials/RenderMaterialGeneration.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Textures/TextureCache.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_materialCacheLogger, "Renderer.MaterialCache");

MaterialCache::MaterialCache(TextureCache& textureCache, RenderHardwareInterface& renderHardwareInterface) noexcept :
    m_textureCache(textureCache),
    m_renderHardwareInterface(renderHardwareInterface)
{
}

MaterialCache::~MaterialCache() noexcept = default;

void MaterialCache::BuildMaterials(const RenderMaterialTable& materials, std::uint64_t sourceRevision, PreparedRenderScene& preparedScene)
{
	const std::uint64_t textureRevision = m_textureCache.GetBindingRevision();
	const bool bRebuildRequiredSourceRevision = m_currentGeneration == nullptr || m_currentGeneration->GetSourceRevision() != sourceRevision;
	const bool bRebuildRequired = bRebuildRequiredSourceRevision || (m_currentGeneration->GetTextureRevision() != textureRevision);
	if (bRebuildRequired)
	{
		Rebuild(materials, sourceRevision, textureRevision);
	}

	preparedScene.materialGeneration = m_currentGeneration;
	preparedScene.materials = m_currentGeneration->GetMaterials();
	PublishMaterialTextureTable(preparedScene);
}

void MaterialCache::Rebuild(const RenderMaterialTable& materials, std::uint64_t sourceRevision, std::uint64_t textureRevision)
{
	std::shared_ptr<RenderMaterialGeneration> output(new RenderMaterialGeneration(GetNextGeneration(), sourceRevision, textureRevision));
	BuildMaterialBindings(materials, *output);
	UploadMaterialBuffer(*output);
	m_currentGeneration = std::move(output);
	m_textureCache.CommitBindingRevision(textureRevision);
}

void MaterialCache::Reset() noexcept
{
	m_currentGeneration.reset();
}

void MaterialCache::PublishMaterialTextureTable(PreparedRenderScene& preparedScene) const noexcept
{
	const MaterialTextureTable& textureTable = m_currentGeneration->GetTextureTable();
	const std::uint32_t descriptorCount = textureTable.GetTextureCount();
	const RhiDescriptorTableBinding binding = textureTable.GetTableBinding();
	preparedScene.materialTextureTable = ResolvedMaterialTextureTable{.Binding = binding, .DescriptorCount = descriptorCount, .Generation = m_currentGeneration->GetGeneration()};
}

std::uint64_t MaterialCache::GetNextGeneration() const noexcept
{
	const std::uint64_t currentGeneration = m_currentGeneration != nullptr ? m_currentGeneration->GetGeneration() : 0u;
	const std::uint64_t nextGeneration = currentGeneration + 1u;
	if (nextGeneration == 0u)
	{
		Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Material cache generation overflowed.");
	}
	return nextGeneration;
}
