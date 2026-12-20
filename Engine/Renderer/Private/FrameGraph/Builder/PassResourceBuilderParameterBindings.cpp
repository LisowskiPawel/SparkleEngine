#include "PCH.h"
#include "FrameGraph/Builder/PassResourceBuilder.h"

#include <cassert>

static ResourceUsage GetFrameGraphUsage(const PassParameterDesc& parameter) noexcept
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

void PassResourceBuilder::DeclareParameterUsages(const PassParameterSet& parameterSet) noexcept
{
	const auto& layout = parameterSet.GetLayout();
	const auto& parameters = layout.GetParameters();
	for (std::uint32_t index = 0; index < parameters.size(); ++index)
	{
		const auto& parameter = parameters[index];
		const auto& binding = *parameterSet.GetBinding(index);
		if (binding.IsUnboundGraphParameter())
		{
			parameterSet.ReportInvalidBindings(layout.GetDebugName().c_str());
		}
		if (const auto* attachment = binding.AsAttachment())
		{
			const auto usage = GetFrameGraphUsage(parameter);
			const bool bReadOnlyDepth = usage == ResourceUsage::DepthWrite && attachment->DepthStencilAccess == FrameGraphDepthStencilAccess::ReadOnly;
			DeclareUsage(attachment->Handle.GetResourceHandle(), bReadOnlyDepth ? ResourceUsage::DepthRead : usage, parameter.Name);
		}
		else if (const auto* accelerationStructure = binding.AsAccelerationStructureHandle())
		{
			DeclareUsage(accelerationStructure->GetResourceHandle(), ResourceUsage::AccelerationStructureRead, parameter.Name);
		}
		else if (const auto* resource = binding.AsResource())
		{
			DeclareUsage(*resource, GetFrameGraphUsage(parameter), parameter.Name);
		}
	}
}
