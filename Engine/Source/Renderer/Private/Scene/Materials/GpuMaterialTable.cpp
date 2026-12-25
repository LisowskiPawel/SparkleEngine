#include "Scene/Materials/GpuMaterialTable.h"
#include "RHI/Public/Bindings/RhiBindingSet.h"

GpuMaterialTable::GpuMaterialTable(std::uint64_t generation, std::uint64_t sourceRevision, std::uint64_t textureRevision) noexcept :
	m_sourceRevision(sourceRevision),
	m_textureRevision(textureRevision),
	m_generation(generation)
{
}

GpuMaterialTable::~GpuMaterialTable() noexcept = default;

GpuSceneBufferView GpuMaterialTable::GetMaterialBufferBinding() const noexcept
{
	return GpuSceneBufferView::FromBuffer(m_materialBuffer);
}
