// Describes the members of shader parameter structs to shader reflection.

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <vector>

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
	return {.Parameter = {.Name = name, .Kind = GetResourceSemantic(kind), .ArrayCount = arrayCount}, .MemberKind = memberKind, .Member = member, .Kind = kind, .Dimension = dimension};
}

ShaderParameterStructFieldDesc DescribeShaderUniform(const char* name, ShaderParameterMemberAccessor member, std::uint32_t sizeInBytes, std::uint32_t alignmentInBytes)
{
	return {
		.Parameter = {.Name = name, .Kind = ShaderParameterSemanticKind::UniformData, .ValueSizeInBytes = sizeInBytes},
		.MemberKind = ShaderParameterMemberKind::UniformValue,
		.Member = member,
		.Kind = CookedShaderResourceKind::ConstantBuffer,
		.Dimension = CookedShaderResourceDimension::Buffer,
		.ValueAlignmentInBytes = alignmentInBytes};
}

ShaderParameterStructFieldDesc DescribeShaderStaticSampler(const char* name, const RhiSamplerDesc& sampler)
{
	return {.Parameter = {.Name = name, .Kind = ShaderParameterSemanticKind::SamplerSet, .Sampler = sampler}, .Kind = CookedShaderResourceKind::Sampler};
}

ShaderParameterValueDesc DescribeShaderValue(const char* name, float, ShaderParameterMemberAccessor member)
{
	return {.Name = name, .HlslType = "float", .SizeInBytes = sizeof(float), .Member = member};
}

ShaderParameterValueDesc DescribeShaderValue(const char* name, std::uint32_t, ShaderParameterMemberAccessor member)
{
	return {.Name = name, .HlslType = "uint", .SizeInBytes = sizeof(std::uint32_t), .Member = member};
}

ShaderParameterStructDesc ExtendShaderParameterStruct(const ShaderParameterStructDesc& base, const ShaderParameterStructDesc& extension)
{
	std::vector<ShaderParameterStructFieldDesc> fields;
	for (const ShaderParameterStructDesc* const part : {&base, &extension})
	{
		// Building the combined struct lays out the loose values of both again, in one uniform block.
		std::ranges::copy_if(part->Fields, std::back_inserter(fields), [part](const ShaderParameterStructFieldDesc& field) { return field.Parameter.Name != part->AutoParametersName; });
	}
	std::vector<ShaderParameterValueDesc> values = base.Values;
	values.insert(values.end(), extension.Values.begin(), extension.Values.end());
	return ShaderParameterStructDesc::Build(extension.Name, fields, values);
}
