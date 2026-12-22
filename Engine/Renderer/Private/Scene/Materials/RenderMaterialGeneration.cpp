#include "PCH.h"

#include "Scene/Materials/RenderMaterialGeneration.h"
#include "RHI/Public/Bindings/RenderBindingSet.h"

RenderMaterialGeneration::RenderMaterialGeneration(std::uint64_t generation, std::uint64_t sourceRevision, std::uint64_t textureRevision) noexcept :
    m_sourceRevision(sourceRevision),
    m_textureRevision(textureRevision),
    m_generation(generation)
{
}

RenderMaterialGeneration::~RenderMaterialGeneration() noexcept = default;

RenderSceneGpuBufferBinding RenderMaterialGeneration::GetMaterialBufferBinding() const noexcept
{
	return RenderSceneGpuBufferBinding::FromBuffer(m_materialBuffer);
}
