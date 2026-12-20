#include "PCH.h"

#include "ShaderParameters/PassParameterSet.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <cassert>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_passParameterSetLogger, "Renderer.PassParameters");

PassParameterSet::PassParameterSet(const PassParameterLayout& layout, std::vector<bool> graphResourceParameters) :
	m_layout(layout),
	m_bindings(layout.GetParameterCount()),
	m_graphResourceParameters(std::move(graphResourceParameters))
{
	assert(m_graphResourceParameters.size() == layout.GetParameterCount());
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
	std::uint32_t index = 0;
	const PassParameterDesc* parameter = FindParameter(name, index);
	return parameter != nullptr ? GetBinding(index) : nullptr;
}

const PassParameterBinding* PassParameterSet::GetBinding(std::uint32_t index) const noexcept
{
	return index < m_bindings.size() ? &m_bindings[index] : nullptr;
}

bool PassParameterSet::SetResource(const char* name, FrameGraphResourceHandle handle, ShaderParameterResourceDomain domain)
{
	std::uint32_t index = 0;
	const PassParameterDesc* parameter = FindParameter(name, index);
	if (parameter == nullptr || parameter->ResourceDomain != domain)
	{
		return false;
	}

	if (parameter->ArrayCount != 1u || !handle.IsValid())
	{
		return false;
	}

	m_bindings[index].m_value = handle;
	return true;
}

bool PassParameterSet::SetAttachment(const char* name, FrameGraphAttachmentBinding binding)
{
	std::uint32_t index = 0;
	const PassParameterDesc* parameter = FindParameter(name, index);
	if (parameter == nullptr || parameter->ResourceDomain != ShaderParameterResourceDomain::Texture)
	{
		return false;
	}

	const bool bAttachment = parameter->Kind == ShaderParameterSemanticKind::RenderTarget || parameter->Kind == ShaderParameterSemanticKind::DepthTarget;
	if (!bAttachment || !binding.Handle.IsValid())
	{
		return false;
	}

	m_bindings[index].m_value = binding;
	return true;
}

bool PassParameterSet::SetShaderResourceView(const char* name, RhiDescriptorTableBinding descriptorTable)
{
	return SetReadOnlyDescriptorTable(name, {.Table = descriptorTable});
}

bool PassParameterSet::SetShaderResourceView(const char* name, RhiGpuDescriptorHandle descriptorTable)
{
	return SetReadOnlyDescriptorTable(name, {.GpuHandle = descriptorTable});
}

bool PassParameterSet::UsesGraphResource(std::uint32_t index) const noexcept
{
	return index < m_graphResourceParameters.size() && m_graphResourceParameters[index];
}

bool PassParameterSet::SetAccelerationStructure(const char* name, FrameGraphAccelerationStructureHandle handle)
{
	std::uint32_t index = 0;
	const PassParameterDesc* parameter = FindParameter(name, index);
	if (parameter == nullptr || parameter->Kind != ShaderParameterSemanticKind::AccelerationStructure)
	{
		return false;
	}

	if (parameter->ArrayCount != 1u || !handle.IsValid())
	{
		return false;
	}

	m_bindings[index].m_value = handle;
	return true;
}

bool PassParameterSet::SetUniformDataBytes(const char* name, const void* data, std::uint32_t sizeInBytes)
{
	std::uint32_t index = 0;
	const PassParameterDesc* parameter = FindParameter(name, index);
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

bool PassParameterSet::SetSampler(const char* name, RhiSamplerDesc sampler)
{
	std::uint32_t index = 0;
	const PassParameterDesc* parameter = FindParameter(name, index);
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

const PassParameterDesc* PassParameterSet::FindParameter(const char* name, std::uint32_t& outIndex) const noexcept
{
	outIndex = 0;
	if (name == nullptr)
	{
		return nullptr;
	}

	const std::vector<PassParameterDesc>& parameters = m_layout.GetParameters();
	for (std::size_t index = 0; index < parameters.size(); ++index)
	{
		if (parameters[index].Name == name)
		{
			outIndex = static_cast<std::uint32_t>(index);
			return &parameters[index];
		}
	}

	return nullptr;
}

bool PassParameterSet::SetReadOnlyDescriptorTable(const char* name, PassParameterDescriptorTableBindingData binding)
{
	std::uint32_t index = 0;
	const PassParameterDesc* parameter = FindParameter(name, index);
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
