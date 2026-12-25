#include "PCH.h"

#include "FrameGraph/ShaderParameters/PassParameterSet.h"
#include "Core/Public/Diagnostics/Logger.h"

#include <algorithm>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_passParameterSetLogger, "Renderer.PassParameters");

PassParameterSet::PassParameterSet(const ShaderParameterLayout& layout) :
	m_layout(layout),
	m_bindings(layout.GetParameterCount())
{
}

void PassParameterSet::ClearBindings() noexcept
{
	std::ranges::fill(m_bindings, PassParameterBinding{});
}

const PassParameterBinding* PassParameterSet::FindBinding(std::string_view name) const noexcept
{
	const auto* parameter = m_layout.FindParameter(name);
	return parameter ? &m_bindings[static_cast<std::size_t>(parameter - m_layout.GetParameters().data())] : nullptr;
}

void PassParameterSet::SetResource(std::uint32_t index, FrameGraphResourceHandle handle)
{
	if (handle.IsValid())
	{
		m_bindings[index] = handle;
	}
}

void PassParameterSet::SetShaderResourceView(std::uint32_t index, PassParameterDescriptorTableBindingData view)
{
	if (view.IsBound())
	{
		m_bindings[index] = view;
	}
}

void PassParameterSet::SetUniformData(std::uint32_t index, const void* data, std::uint32_t sizeInBytes)
{
	if (data)
	{
		m_bindings[index] = PassParameterUniformBindingData{.Data = data, .SizeInBytes = sizeInBytes};
	}
}

[[noreturn]] void PassParameterSet::ReportMissingBindings() const noexcept
{
	std::string missing;
	for (std::size_t index = 0; index < m_bindings.size(); ++index)
	{
		if (std::holds_alternative<std::monostate>(m_bindings[index]))
		{
			missing += missing.empty() ? "" : ", ";
			missing += m_layout.GetParameters()[index].Name;
		}
	}
	Diagnostics::Fatal(g_passParameterSetLogger, __FILE__, __LINE__, std::format("Shader pass '{}' has missing bindings: {}.", m_layout.GetDebugName(), missing));
}
