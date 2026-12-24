#include "ShaderParameters/ShaderParameterFields.h"

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, FrameGraphTextureHandle field)
{
	return parameterSet.SetResource(index, field.GetResourceHandle(), ShaderParameterResourceDomain::Texture);
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, FrameGraphBufferHandle field)
{
	return parameterSet.SetResource(index, field.GetResourceHandle(), ShaderParameterResourceDomain::Buffer);
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, FrameGraphAccelerationStructureHandle field)
{
	return parameterSet.SetResource(index, field.GetResourceHandle(), ShaderParameterResourceDomain::AccelerationStructure);
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, RhiDescriptorTableBinding field)
{
	return parameterSet.SetShaderResourceView(index, field);
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, RhiGpuDescriptorHandle field)
{
	return parameterSet.SetShaderResourceView(index, field);
}
