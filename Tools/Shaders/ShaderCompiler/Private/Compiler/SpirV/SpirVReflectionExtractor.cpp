#include "Compiler/SpirV/SpirVReflectionExtractor.h"
#include "Compiler/ShaderCompileRequest.h"
#include <spirv_reflect.h>

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <span>
#include <tuple>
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

static void ReflectDescriptorBindings(std::span<const SpvReflectDescriptorBinding* const> bindings, ShaderReflection& reflection)
{
	reflection.Bindings.reserve(bindings.size());
	for (const auto* native : bindings)
	{
		const auto& descriptor = *native;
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

ShaderReflection NormalizeAndReflectSpirV(std::vector<std::uint8_t>& bytecode, std::span<const ShaderDescriptorBindingRemap> remaps)
{
	spv_reflect::ShaderModule owner(bytecode.size(), bytecode.data());
	if (owner.GetResult() != SPV_REFLECT_RESULT_SUCCESS)
	{
		throw Diagnostics::Error("SPIR-V reflection could not read the compiler output.");
	}

	const auto& module = owner.GetShaderModule();
	std::vector<const SpvReflectDescriptorBinding*> bindings;
	bindings.reserve(module.descriptor_binding_count);
	for (const auto& binding : std::span(module.descriptor_bindings, module.descriptor_binding_count))
	{
		if (!binding.name)
		{
			throw Diagnostics::Error("SPIR-V descriptor has no canonical binding name.");
		}
		const auto remap = std::ranges::find(remaps, binding.name, &ShaderDescriptorBindingRemap::Name);
		if (remap == remaps.end())
		{
			throw Diagnostics::Error(std::string("SPIR-V descriptor has no unambiguous canonical binding: '") + binding.name + "'.");
		}
		if (owner.ChangeDescriptorBindingNumbers(&binding, remap->Binding, remap->Set) != SPV_REFLECT_RESULT_SUCCESS)
		{
			throw Diagnostics::Error("Could not normalize SPIR-V descriptor binding '" + remap->Name + "'.");
		}
		bindings.push_back(&binding);
	}
	// Match descriptor order after parsing the normalized binary without parsing it again.
	std::ranges::sort(bindings, {}, [](const auto* binding) { return std::tie(binding->binding, binding->spirv_id); });
	ShaderReflection reflection;
	ReflectDescriptorBindings(bindings, reflection);
	ReflectPushConstants(module, reflection);

	const auto size = owner.GetCodeSize();
	const auto* code = owner.GetCode();
	if (!code || size != bytecode.size())
	{
		throw Diagnostics::Error("SPIR-V binding normalization returned an invalid code payload.");
	}
	std::memcpy(bytecode.data(), code, size);
	return reflection;
}
