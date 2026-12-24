#include "PCH.h"
#include "Scene/Materials/MaterialTextureTable.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Assets/Shaders/Material/MaterialTextureTableCapacity.hlsli"
#include "RHI/Public/Bindings/RenderBindingSet.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_materialTextureTableLogger, "Renderer.MaterialTextureTable");

MaterialTextureTable::MaterialTextureTable() noexcept = default;

MaterialTextureTable::~MaterialTextureTable() noexcept = default;

std::uint32_t MaterialTextureTable::GetOrAddTextureIndex(RhiResourceViewHandle textureView)
{
	if (!textureView)
	{
		Diagnostics::Fatal(g_materialTextureTableLogger, __FILE__, __LINE__, "Material texture table received an invalid texture view.");
	}

	for (std::uint32_t index = 0u; index < static_cast<std::uint32_t>(m_textureViews.size()); ++index)
	{
		if (m_textureViews[index] == textureView)
		{
			return index;
		}
	}

	if (m_textureViews.size() >= MaterialTextureTableFixedCapacity)
	{
		Diagnostics::Fatal(g_materialTextureTableLogger, __FILE__, __LINE__, "Material texture table exceeded the shader descriptor capacity.");
	}

	const std::uint32_t index = static_cast<std::uint32_t>(m_textureViews.size());
	m_textureViews.push_back(textureView);
	return index;
}

void MaterialTextureTable::BuildBindingSet(RenderHardwareInterface& renderHardwareInterface)
{
	auto bindingSet = renderHardwareInterface.GetDescriptorService().CreateBindingSet(m_textureViews);
	if (!bindingSet)
	{
		Diagnostics::Fatal(g_materialTextureTableLogger, __FILE__, __LINE__, "Material texture binding set could not be created from its resource views.");
	}
	m_bindingSet = std::move(bindingSet);
}

RhiDescriptorTableHandle MaterialTextureTable::GetTableBinding() const noexcept
{
	return m_bindingSet != nullptr ? m_bindingSet->GetTableBinding() : RhiDescriptorTableHandle{};
}
