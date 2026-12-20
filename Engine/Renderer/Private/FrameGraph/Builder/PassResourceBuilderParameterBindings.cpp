#include "PCH.h"
#include "FrameGraph/Builder/PassResourceBuilder.h"

#include "Core/Public/Diagnostics/Logger.h"

#include <cassert>
#include <format>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_passResourceBuilderLogger, "Renderer.FrameGraph");

void PassResourceBuilder::DeclareParameterUsages(const PassParameterSet& parameterSet) noexcept
{
	const PassParameterLayout& layout = parameterSet.GetLayout();
	const std::vector<PassParameterDesc>& parameters = layout.GetParameters();

	for (std::uint32_t index = 0; index < static_cast<std::uint32_t>(parameters.size()); ++index)
	{
		if (parameterSet.UsesGraphResource(index))
		{
			DeclareGraphBinding(layout, parameters[index], *parameterSet.GetBinding(index));
		}
	}
}

void PassResourceBuilder::DeclareGraphBinding(const PassParameterLayout& layout, const PassParameterDesc& parameter, const PassParameterBinding& binding) noexcept
{
	if (!binding.IsBound())
	{
		const std::string message = std::format("Graph pass '{}' has no binding for '{}'.", layout.GetDebugName(), parameter.Name);
		Diagnostics::Fatal(g_passResourceBuilderLogger, __FILE__, __LINE__, message);
	}
	if (binding.AsDescriptorTableData() != nullptr)
	{
		return;
	}

	const ResourceUsage usage = GetFrameGraphUsage(parameter);
	if (const FrameGraphAttachmentBinding* attachment = binding.AsAttachment())
	{
		const bool bReadOnlyDepth = usage == ResourceUsage::DepthWrite && attachment->DepthStencilAccess == FrameGraphDepthStencilAccess::ReadOnly;
		DeclareUsage(attachment->Handle.GetResourceHandle(), bReadOnlyDepth ? ResourceUsage::DepthRead : usage, parameter.Name);
		return;
	}
	if (const FrameGraphAccelerationStructureHandle* accelerationStructure = binding.AsAccelerationStructureHandle())
	{
		DeclareUsage(accelerationStructure->GetResourceHandle(), usage, parameter.Name);
		return;
	}
	if (const FrameGraphResourceHandle* resource = binding.AsResource())
	{
		DeclareUsage(*resource, usage, parameter.Name);
		return;
	}

	const std::string message = std::format("Graph pass '{}' has an incompatible binding for '{}'.", layout.GetDebugName(), parameter.Name);
	Diagnostics::Fatal(g_passResourceBuilderLogger, __FILE__, __LINE__, message);
}

ResourceUsage PassResourceBuilder::GetFrameGraphUsage(const PassParameterDesc& parameter) noexcept
{
	switch (parameter.Kind)
	{
		case ShaderParameterSemanticKind::ReadTexture:
		case ShaderParameterSemanticKind::ReadBuffer:
			return ResourceUsage::ShaderRead;
		case ShaderParameterSemanticKind::RWTexture:
		case ShaderParameterSemanticKind::RWBuffer:
			return ResourceUsage::UnorderedAccess;
		case ShaderParameterSemanticKind::RenderTarget:
			return ResourceUsage::RenderTarget;
		case ShaderParameterSemanticKind::DepthTarget:
			return ResourceUsage::DepthWrite;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return ResourceUsage::AccelerationStructureRead;
		case ShaderParameterSemanticKind::UniformData:
		case ShaderParameterSemanticKind::SamplerSet:
		default:
			assert(false);
			return ResourceUsage::ShaderRead;
	}
}
