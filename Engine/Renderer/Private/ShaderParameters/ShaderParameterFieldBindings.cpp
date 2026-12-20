#include "ShaderParameters/ShaderParameterFields.h"

ShaderTexture2DSRV::ShaderTexture2DSRV() = default;
ShaderAccelerationStructure::ShaderAccelerationStructure() = default;
ShaderSamplerSet::ShaderSamplerSet() = default;

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>& field)
{
	return parameterSet.SetResource(index, field.GetHandle().GetResourceHandle(), ShaderParameterResourceDomain::Texture);
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderParameterFields::GraphResourceField<FrameGraphBufferHandle>& field)
{
	return parameterSet.SetResource(index, field.GetHandle().GetResourceHandle(), ShaderParameterResourceDomain::Buffer);
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderTexture2DSRV& field)
{
	return parameterSet.SetShaderResourceView(index, field.GetDescriptorTable());
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderBufferDescriptorSRV& field)
{
	return parameterSet.SetShaderResourceView(index, field.GetView());
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderAccelerationStructure& field)
{
	return parameterSet.SetAccelerationStructure(index, field.GetHandle());
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderRenderTarget& field)
{
	return parameterSet.SetAttachment(index, field.GetBinding());
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderDepthTarget& field)
{
	return parameterSet.SetAttachment(index, field.GetBinding());
}

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderSamplerSet& field)
{
	if (!field.IsBound())
	{
		return false;
	}

	return parameterSet.SetSampler(index, field.GetSampler());
}
