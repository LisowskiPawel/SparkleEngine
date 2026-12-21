#include "PCH.h"

#include "Scene/Materials/RenderMaterialGeneration.h"
#include "RHI/Public/Bindings/RenderBindingSet.h"
#include "ShaderData/MaterialShaderData.h"

#include <algorithm>

RenderMaterialGeneration::RenderMaterialGeneration(std::uint64_t generation, std::uint64_t sourceRevision, std::uint64_t textureRevision) noexcept :
    m_sourceRevision(sourceRevision),
    m_textureRevision(textureRevision),
    m_generation(generation)
{
}

RenderMaterialGeneration::~RenderMaterialGeneration() noexcept = default;

RenderSceneGpuBufferBinding RenderMaterialGeneration::GetMaterialBufferBinding() const noexcept
{
	return {.Resource = m_materialBuffer.GetResource(), .SizeInBytes = std::max(m_materials.size(), std::size_t{1}) * sizeof(MaterialShaderData), .StrideInBytes = sizeof(MaterialShaderData)};
}
