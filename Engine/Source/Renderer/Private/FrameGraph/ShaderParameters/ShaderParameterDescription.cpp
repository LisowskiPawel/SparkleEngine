// Describes the members of shader parameter structs to shader reflection.

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"

#include <cassert>

static ShaderParameterSemanticKind GetResourceSemantic(CookedShaderResourceKind kind)
{
	switch (kind)
	{
		case CookedShaderResourceKind::Texture:
			return ShaderParameterSemanticKind::ReadTexture;
		case CookedShaderResourceKind::RWTexture:
			return ShaderParameterSemanticKind::RWTexture;
		case CookedShaderResourceKind::StructuredBuffer:
			return ShaderParameterSemanticKind::ReadBuffer;
		case CookedShaderResourceKind::RWStructuredBuffer:
			return ShaderParameterSemanticKind::RWBuffer;
		case CookedShaderResourceKind::AccelerationStructure:
			return ShaderParameterSemanticKind::AccelerationStructure;
		default:
			assert(false && "No shader parameter macro declares this kind of resource.");
			return {};
	}
}

ShaderParameterStructFieldDesc DescribeShaderResource(
	const char* name,
	ShaderParameterMemberKind memberKind,
	CookedShaderResourceKind kind,
	CookedShaderResourceDimension dimension,
	ShaderParameterMemberAccessor member,
	std::uint32_t arrayCount)
{
	ShaderParameterStructFieldDesc describeShaderResource =
		{.Parameter = {.Name = name, .Kind = GetResourceSemantic(kind), .ArrayCount = arrayCount}, .MemberKind = memberKind, .Member = {member}, .Kind = kind, .Dimension = dimension};
	return describeShaderResource;
}

ShaderParameterStructFieldDesc DescribeShaderUniform(const char* name, ShaderParameterMemberAccessor member, std::uint32_t sizeInBytes, std::uint32_t alignmentInBytes)
{
	ShaderParameterStructFieldDesc describeShaderUniform = {
		.Parameter = {.Name = name, .Kind = ShaderParameterSemanticKind::UniformData, .ValueSizeInBytes = sizeInBytes},
		.MemberKind = ShaderParameterMemberKind::UniformValue,
		.Member = {member},
		.Kind = CookedShaderResourceKind::ConstantBuffer,
		.Dimension = CookedShaderResourceDimension::Buffer,
		.ValueAlignmentInBytes = alignmentInBytes};
	return describeShaderUniform;
}

ShaderParameterStructFieldDesc DescribeShaderStaticSampler(const char* name, const RhiSamplerDesc& sampler)
{
	ShaderParameterStructFieldDesc describeShaderStaticSampler = {
		.Parameter = {.Name = name, .Kind = ShaderParameterSemanticKind::SamplerSet, .Sampler = sampler},
		.Kind = CookedShaderResourceKind::Sampler};
	return describeShaderStaticSampler;
}

ShaderParameterValueDesc DescribeShaderValue(const char* name, float, ShaderParameterMemberAccessor member)
{
	ShaderParameterValueDesc describeShaderValue = {.Name = name, .HlslType = "float", .SizeInBytes = sizeof(float), .Member = {member}};
	return describeShaderValue;
}

ShaderParameterValueDesc DescribeShaderValue(const char* name, std::uint32_t, ShaderParameterMemberAccessor member)
{
	ShaderParameterValueDesc describeShaderValue = {.Name = name, .HlslType = "uint", .SizeInBytes = sizeof(std::uint32_t), .Member = {member}};
	return describeShaderValue;
}
