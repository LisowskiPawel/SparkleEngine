#include "FrameGraph/Builder/PassResourceBuilder.h"

#include <cassert>

static ResourceUsage GetFrameGraphUsage(const ShaderParameterDesc& parameter) noexcept
{
	switch (parameter.Kind)
	{
		case ShaderParameterSemanticKind::ReadTexture:
		case ShaderParameterSemanticKind::ReadBuffer:
			return ResourceUsage::ShaderRead;
		case ShaderParameterSemanticKind::RWTexture:
		case ShaderParameterSemanticKind::RWBuffer:
			return ResourceUsage::UnorderedAccess;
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
	const auto& parameters = parameterSet.GetLayout().GetParameters();
	const auto& bindings = parameterSet.GetBindings();
	for (std::size_t index = 0; index < parameters.size(); ++index)
	{
		if (const auto* resource = std::get_if<FrameGraphResourceHandle>(&bindings[index]))
		{
			DeclareUsage(*resource, GetFrameGraphUsage(parameters[index]), parameters[index].Name);
		}
	}
}
