#include "Compiler/SpirV/SpirVReflectionExtractor.h"
#include <spirv_reflect.h>

#include "Core/Public/Diagnostics/Error.h"

#include <span>
#include <vector>
#include <utility>

static CookedShaderResourceKind MapDescriptorType(SpvReflectDescriptorType type, SpvDim dim, SpvReflectDecorationFlags decorationFlags)
{
	switch (type)
	{
		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLER:
			return CookedShaderResourceKind::Sampler;
		case SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
			return (dim == SpvDimBuffer) ? CookedShaderResourceKind::TypedBuffer : CookedShaderResourceKind::Texture;
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
			return (dim == SpvDimBuffer) ? CookedShaderResourceKind::RWTypedBuffer : CookedShaderResourceKind::RWTexture;
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:
			return CookedShaderResourceKind::TypedBuffer;
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:
			return CookedShaderResourceKind::RWTypedBuffer;
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
			return CookedShaderResourceKind::ConstantBuffer;
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
			return (decorationFlags & SPV_REFLECT_DECORATION_NON_WRITABLE) != 0u ? CookedShaderResourceKind::StructuredBuffer : CookedShaderResourceKind::RWStructuredBuffer;
		case SPV_REFLECT_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR:
			return CookedShaderResourceKind::AccelerationStructure;
		default:
			return CookedShaderResourceKind::Unknown;
	}
}

static CookedShaderResourceDimension MapImageDim(SpvDim dim, std::uint32_t arrayed, std::uint32_t ms)
{
	switch (dim)
	{
		case SpvDim1D:
			return arrayed ? CookedShaderResourceDimension::Texture1DArray : CookedShaderResourceDimension::Texture1D;
		case SpvDim2D:
			if (ms != 0u)
			{
				return arrayed ? CookedShaderResourceDimension::Texture2DMSArray : CookedShaderResourceDimension::Texture2DMS;
			}
			return arrayed ? CookedShaderResourceDimension::Texture2DArray : CookedShaderResourceDimension::Texture2D;
		case SpvDim3D:
			return CookedShaderResourceDimension::Texture3D;
		case SpvDimCube:
			return arrayed ? CookedShaderResourceDimension::TextureCubeArray : CookedShaderResourceDimension::TextureCube;
		case SpvDimBuffer:
			return CookedShaderResourceDimension::Buffer;
		default:
			return CookedShaderResourceDimension::Unknown;
	}
}

static void ReadBlockMembers(const SpvReflectBlockVariable& block, std::uint32_t parentOffset, std::vector<ShaderReflectionConstantBufferMember>& members)
{
	for (const auto& member : std::span(block.members, block.member_count))
	{
		const auto offset = parentOffset + member.offset;
		members.push_back({.Name = member.name ? member.name : "", .OffsetInBytes = offset, .SizeInBytes = member.size});
		ReadBlockMembers(member, offset, members);
	}
}

static void ReflectDescriptorBindings(const SpvReflectShaderModule& module, ShaderReflection& reflection)
{
	const std::span bindings(module.descriptor_bindings, module.descriptor_binding_count);
	reflection.Bindings.reserve(bindings.size());
	for (const auto& descriptor : bindings)
	{
		ShaderReflectionResourceBinding binding;
		const bool bNamedBinding = descriptor.name && descriptor.name[0] != '\0';
		const bool bHasTypeName = !bNamedBinding && descriptor.type_description;
		const char* typeName = bHasTypeName ? descriptor.type_description->type_name : nullptr;
		binding.Name = bNamedBinding ? descriptor.name : (typeName ? typeName : "");
		binding.Kind = MapDescriptorType(descriptor.descriptor_type, descriptor.image.dim, descriptor.decoration_flags);
		binding.Dimension = MapImageDim(descriptor.image.dim, descriptor.image.arrayed, descriptor.image.ms);
		switch (binding.Kind)
		{
			case CookedShaderResourceKind::ConstantBuffer:
			case CookedShaderResourceKind::StructuredBuffer:
			case CookedShaderResourceKind::ByteAddressBuffer:
			case CookedShaderResourceKind::TypedBuffer:
			case CookedShaderResourceKind::RWStructuredBuffer:
			case CookedShaderResourceKind::RWByteAddressBuffer:
			case CookedShaderResourceKind::RWTypedBuffer:
				binding.Dimension = CookedShaderResourceDimension::Buffer;
				break;
			default:
				break;
		}

		binding.Set = descriptor.set;
		binding.Slot = descriptor.binding;
		binding.ArrayCount = (descriptor.count == 0u) ? 1u : descriptor.count;

		if (binding.Kind == CookedShaderResourceKind::ConstantBuffer)
		{
			ShaderReflectionConstantBuffer cb;
			cb.Name = binding.Name;
			ReadBlockMembers(descriptor.block, 0u, cb.Members);
			reflection.ConstantBuffers.push_back(std::move(cb));
		}

		reflection.Bindings.push_back(std::move(binding));
	}
}

static void ReflectPushConstants(const SpvReflectShaderModule& module, ShaderReflection& reflection)
{
	for (const auto& block : std::span(module.push_constant_blocks, module.push_constant_block_count))
	{
		ShaderReflectionConstantBuffer buffer{.Name = block.name ? block.name : "PushConstants"};
		ReadBlockMembers(block, 0u, buffer.Members);
		reflection.Bindings.push_back({.Name = buffer.Name, .Kind = CookedShaderResourceKind::PushConstantBlock});
		reflection.ConstantBuffers.push_back(std::move(buffer));
	}
}

ShaderReflection ExtractSpirVReflection(std::span<const std::uint8_t> bytecode)
{
	ShaderReflection reflection;

	if (bytecode.empty())
	{
		throw Diagnostics::Error("SPIR-V reflection: empty bytecode");
	}

	spv_reflect::ShaderModule owner(bytecode.size(), bytecode.data());
	if (owner.GetResult() != SPV_REFLECT_RESULT_SUCCESS)
	{
		throw Diagnostics::Error("SPIR-V reflection: spvReflectCreateShaderModule failed");
	}

	const SpvReflectShaderModule& module = owner.GetShaderModule();
	ReflectDescriptorBindings(module, reflection);

	ReflectPushConstants(module, reflection);

	return reflection;
}
