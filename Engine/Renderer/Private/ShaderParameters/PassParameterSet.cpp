#include "PCH.h"

#include "ShaderParameters/PassParameterSet.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_passParameterSetLogger, "Renderer.PassParameters");

PassParameterSet::PassParameterSet(const PassParameterLayout& layout) :
    m_layout(layout),
    m_bindings(layout.GetParameterCount())
{
}

void PassParameterSet::ClearBindings() noexcept
{
	for (PassParameterBinding& binding : m_bindings)
	{
		binding.m_value.emplace<std::monostate>();
	}
}

const PassParameterBinding* PassParameterSet::FindBinding(const char* name) const noexcept
{
	const auto* parameter = name ? m_layout.FindParameter(name) : nullptr;
	return parameter ? GetBinding(static_cast<std::uint32_t>(parameter - m_layout.GetParameters().data())) : nullptr;
}

const PassParameterBinding* PassParameterSet::GetBinding(std::uint32_t index) const noexcept
{
	return index < m_bindings.size() ? &m_bindings[index] : nullptr;
}

bool PassParameterSet::SetResource(std::uint32_t index, FrameGraphResourceHandle handle, ShaderParameterResourceDomain domain)
{
	const PassParameterDesc* parameter = GetParameter(index);
	if (parameter == nullptr || parameter->ResourceDomain != domain)
	{
		return false;
	}

	if (parameter->ArrayCount != 1u || !handle.IsValid())
	{
		m_bindings[index].m_value.emplace<UnboundGraphParameter>();
		return false;
	}

	m_bindings[index].m_value = handle;
	return true;
}

bool PassParameterSet::SetAttachment(std::uint32_t index, FrameGraphAttachmentBinding binding)
{
	const PassParameterDesc* parameter = GetParameter(index);
	if (parameter == nullptr || parameter->ResourceDomain != ShaderParameterResourceDomain::Texture)
	{
		return false;
	}

	const bool bAttachment = parameter->Kind == ShaderParameterSemanticKind::RenderTarget || parameter->Kind == ShaderParameterSemanticKind::DepthTarget;
	if (!bAttachment || !binding.Handle.IsValid())
	{
		m_bindings[index].m_value.emplace<UnboundGraphParameter>();
		return false;
	}

	m_bindings[index].m_value = binding;
	return true;
}

bool PassParameterSet::SetShaderResourceView(std::uint32_t index, RhiDescriptorTableBinding descriptorTable)
{
	return SetReadOnlyDescriptorTable(index, {.Table = descriptorTable});
}

bool PassParameterSet::SetShaderResourceView(std::uint32_t index, RhiGpuDescriptorHandle descriptorTable)
{
	return SetReadOnlyDescriptorTable(index, {.GpuHandle = descriptorTable});
}

bool PassParameterSet::SetAccelerationStructure(std::uint32_t index, FrameGraphAccelerationStructureHandle handle)
{
	const PassParameterDesc* parameter = GetParameter(index);
	if (parameter == nullptr || parameter->Kind != ShaderParameterSemanticKind::AccelerationStructure)
	{
		return false;
	}

	if (parameter->ArrayCount != 1u || !handle.IsValid())
	{
		m_bindings[index].m_value.emplace<UnboundGraphParameter>();
		return false;
	}

	m_bindings[index].m_value = handle;
	return true;
}

bool PassParameterSet::SetUniformDataBytes(std::uint32_t index, const void* data, std::uint32_t sizeInBytes)
{
	const PassParameterDesc* parameter = GetParameter(index);
	if (parameter == nullptr || parameter->ResourceDomain != ShaderParameterResourceDomain::Uniform)
	{
		return false;
	}

	if (data == nullptr || sizeInBytes == 0 || parameter->ValueSizeInBytes != sizeInBytes)
	{
		return false;
	}

	m_bindings[index].m_value = PassParameterUniformBindingData{.Data = data, .SizeInBytes = sizeInBytes};
	return true;
}

bool PassParameterSet::SetSampler(std::uint32_t index, RhiSamplerDesc sampler)
{
	const PassParameterDesc* parameter = GetParameter(index);
	if (parameter == nullptr || parameter->ResourceDomain != ShaderParameterResourceDomain::Sampler)
	{
		return false;
	}

	m_bindings[index].m_value = sampler;
	return true;
}

bool PassParameterSet::HasAllRequiredBindings() const noexcept
{
	if (m_bindings.size() != m_layout.GetParameterCount())
	{
		return false;
	}

	for (const PassParameterBinding& binding : m_bindings)
	{
		if (!binding.IsBound())
		{
			return false;
		}
	}

	return true;
}

[[noreturn]] void PassParameterSet::ReportInvalidBindings(const char* passName) const noexcept
{
	std::string message = "Shader pass '";
	message += passName != nullptr ? passName : "<unnamed>";
	message += "' has invalid parameters: ";
	const std::vector<PassParameterDesc>& parameters = m_layout.GetParameters();
	bool bFoundMissingBinding = false;
	for (std::size_t index = 0; index < parameters.size() && index < m_bindings.size(); ++index)
	{
		if (!m_bindings[index].IsBound())
		{
			message += bFoundMissingBinding ? ", " : "missing bindings ";
			message += parameters[index].Name;
			bFoundMissingBinding = true;
		}
	}
	if (!bFoundMissingBinding)
	{
		message += "incomplete bindings";
	}
	message += ".";
	Diagnostics::Fatal(g_passParameterSetLogger, __FILE__, __LINE__, message);
}

const PassParameterDesc* PassParameterSet::GetParameter(std::uint32_t index) const noexcept
{
	const auto& parameters = m_layout.GetParameters();
	return index < parameters.size() ? &parameters[index] : nullptr;
}

bool PassParameterSet::SetReadOnlyDescriptorTable(std::uint32_t index, PassParameterDescriptorTableBindingData binding)
{
	const PassParameterDesc* parameter = GetParameter(index);
	if (parameter == nullptr || !binding.IsBound())
	{
		return false;
	}
	if (parameter->Kind != ShaderParameterSemanticKind::ReadTexture && parameter->Kind != ShaderParameterSemanticKind::ReadBuffer)
	{
		return false;
	}

	m_bindings[index].m_value = binding;
	return true;
}
