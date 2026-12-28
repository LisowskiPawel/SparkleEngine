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
	ShaderParameterStructFieldDesc describeShaderResource =
		{.Parameter = {.Name = name, .Kind = GetResourceSemantic(kind), .ArrayCount = arrayCount}, .MemberKind = memberKind, .Member = member, .Kind = kind, .Dimension = dimension};
	return describeShaderResource;
}

ShaderParameterStructFieldDesc DescribeShaderUniform(const char* name, ShaderParameterMemberAccessor member, std::uint32_t sizeInBytes, std::uint32_t alignmentInBytes)
{
	ShaderParameterStructFieldDesc describeShaderUniform = {
		.Parameter = {.Name = name, .Kind = ShaderParameterSemanticKind::UniformData, .ValueSizeInBytes = sizeInBytes},
		.MemberKind = ShaderParameterMemberKind::UniformValue,
		.Member = member,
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
	ShaderParameterValueDesc describeShaderValue = {.Name = name, .HlslType = "float", .SizeInBytes = sizeof(float), .Member = member};
	return describeShaderValue;
}

ShaderParameterValueDesc DescribeShaderValue(const char* name, std::uint32_t, ShaderParameterMemberAccessor member)
{
	ShaderParameterValueDesc describeShaderValue = {.Name = name, .HlslType = "uint", .SizeInBytes = sizeof(std::uint32_t), .Member = member};
	return describeShaderValue;
}

ShaderParameterStructDesc ExtendShaderParameterStruct(const ShaderParameterStructDesc& base, const ShaderParameterStructDesc& extension)
{
	std::vector<ShaderParameterStructFieldDesc> fields;
	for (const ShaderParameterStructDesc* const part : {&base, &extension})
	{
		// Building the combined struct lays out the loose values of both again, in one uniform block.
		std::ranges::copy_if(
			part->Fields,
			std::back_inserter(fields),
			[part](const ShaderParameterStructFieldDesc& field)
			{
				const bool bMatches = field.Parameter.Name != part->AutoParametersName;
				return bMatches;
			});
	}

	std::vector<ShaderParameterValueDesc> values = base.Values;
	values.insert(values.end(), extension.Values.begin(), extension.Values.end());
	auto extendShaderParameterStruct = ShaderParameterStructDesc::Build(extension.Name, fields, values);
	return extendShaderParameterStruct;
}
