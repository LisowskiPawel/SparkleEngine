// Makes SPIR-V shaders agree on descriptor bindings across the catalog and translates their reflection for the cook.

#include "Compiler/ShaderCompileJob.h"

#include "Core/Public/Diagnostics/Error.h"

#include <spirv_reflect.h>

#include <algorithm>
#include <cstring>
#include <format>
#include <span>
#include <string_view>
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
		{
			const auto descriptorType = (dim == SpvDimBuffer) ? CookedShaderResourceKind::TypedBuffer : CookedShaderResourceKind::Texture;
			return descriptorType;
		}

		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
		{
			const auto descriptorType = (dim == SpvDimBuffer) ? CookedShaderResourceKind::RWTypedBuffer : CookedShaderResourceKind::RWTexture;
			return descriptorType;
		}

		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:
			return CookedShaderResourceKind::TypedBuffer;
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:
			return CookedShaderResourceKind::RWTypedBuffer;
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
			return CookedShaderResourceKind::ConstantBuffer;
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
		{
			const auto descriptorType = (decorationFlags & SPV_REFLECT_DECORATION_NON_WRITABLE) != 0u ? CookedShaderResourceKind::StructuredBuffer : CookedShaderResourceKind::RWStructuredBuffer;
			return descriptorType;
		}

		case SPV_REFLECT_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR:
			return CookedShaderResourceKind::AccelerationStructure;
		default:
			return CookedShaderResourceKind::Unknown;
	}
}

static CookedShaderResourceDimension MapDescriptorDimension(const SpvReflectDescriptorBinding& descriptor)
{
	const SpvReflectImageTraits& image = descriptor.image;
	switch (descriptor.descriptor_type)
	{
		case SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
			break;
		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR:
			return CookedShaderResourceDimension::Unknown;
		default:
			return CookedShaderResourceDimension::Buffer;
	}

	const bool bArray = image.arrayed != 0u;
	switch (image.dim)
	{
		case SpvDim1D:
		{
			const auto descriptorDimension = bArray ? CookedShaderResourceDimension::Texture1DArray : CookedShaderResourceDimension::Texture1D;
			return descriptorDimension;
		}

		case SpvDim2D:
		{
			const bool bHasMs = image.ms != 0u;
			if (bHasMs)
			{
				const auto descriptorDimension = bArray ? CookedShaderResourceDimension::Texture2DMSArray : CookedShaderResourceDimension::Texture2DMS;
				return descriptorDimension;
			}
		}

			{
				const auto descriptorDimension = bArray ? CookedShaderResourceDimension::Texture2DArray : CookedShaderResourceDimension::Texture2D;
				return descriptorDimension;
			}

		case SpvDim3D:
			return CookedShaderResourceDimension::Texture3D;
		case SpvDimCube:
		{
			const auto descriptorDimension = bArray ? CookedShaderResourceDimension::TextureCubeArray : CookedShaderResourceDimension::TextureCube;
			return descriptorDimension;
		}

		case SpvDimBuffer:
			return CookedShaderResourceDimension::Buffer;
		default:
			return CookedShaderResourceDimension::Unknown;
	}
}

static void ReadBlockMembers(const SpvReflectBlockVariable& block, std::uint32_t parentOffset, std::vector<ShaderReflectionConstantBufferMember>& members)
{
	for (const SpvReflectBlockVariable& member : std::span(block.members, block.member_count))
	{
		const std::uint32_t offset = parentOffset + member.offset;
		members.push_back({.Name = member.name ? member.name : "", .OffsetInBytes = offset, .SizeInBytes = member.size});
		ReadBlockMembers(member, offset, members);
	}
}

static void ReflectDescriptorBindings(std::span<const SpvReflectDescriptorBinding* const> bindings, ShaderReflection& reflection)
{
	for (const SpvReflectDescriptorBinding* descriptor : bindings)
	{
		reflection.Bindings.push_back(
			{.Name = descriptor->name,
				.Kind = MapDescriptorType(descriptor->descriptor_type, descriptor->image.dim, descriptor->decoration_flags),
				.Dimension = MapDescriptorDimension(*descriptor),
				.Set = descriptor->set,
				.Slot = descriptor->binding,
				.ArrayCount = std::max(descriptor->count, 1u)});

		const bool bIsConstantBuffer = reflection.Bindings.back().Kind == CookedShaderResourceKind::ConstantBuffer;
		if (bIsConstantBuffer)
		{
			ShaderReflectionConstantBuffer& buffer = reflection.ConstantBuffers.emplace_back(descriptor->name);
			ReadBlockMembers(descriptor->block, 0u, buffer.Members);
		}
	}
}

static void ReflectPushConstants(const SpvReflectShaderModule& module, ShaderReflection& reflection)
{
	for (const SpvReflectBlockVariable& block : std::span(module.push_constant_blocks, module.push_constant_block_count))
	{
		ShaderReflectionConstantBuffer buffer{.Name = block.name ? block.name : "PushConstants"};
		ReadBlockMembers(block, 0u, buffer.Members);
		reflection.Bindings.push_back({.Name = buffer.Name, .Kind = CookedShaderResourceKind::PushConstantBlock});
		reflection.ConstantBuffers.push_back(std::move(buffer));
	}
}

ShaderReflection NormalizeAndReflectSpirV(std::vector<std::uint8_t>& bytecode, std::span<const ShaderDescriptorBinding> remaps)
{
	spv_reflect::ShaderModule owner(bytecode.size(), bytecode.data());
	const bool bGetResultDiffers = owner.GetResult() != SPV_REFLECT_RESULT_SUCCESS;
	if (bGetResultDiffers)
	{
		throw Diagnostics::Error("SPIR-V reflection could not read the compiler output.");
	}

	const SpvReflectShaderModule& module = owner.GetShaderModule();
	std::vector<const SpvReflectDescriptorBinding*> bindings;
	for (const SpvReflectDescriptorBinding& binding : std::span(module.descriptor_bindings, module.descriptor_binding_count))
	{
		const std::string_view name = binding.name ? binding.name : "";
		const auto remap = std::ranges::find(remaps, name, &ShaderDescriptorBinding::Name);
		const bool bMissingRemap = remap == remaps.end();
		if (bMissingRemap)
		{
			const std::string message = std::format("SPIR-V descriptor '{}' has no unambiguous canonical binding.", name);
			throw Diagnostics::Error(message);
		}

		const bool bChangeDescriptorBindingNumbersDiffers = owner.ChangeDescriptorBindingNumbers(&binding, remap->Binding, 0) != SPV_REFLECT_RESULT_SUCCESS;
		if (bChangeDescriptorBindingNumbersDiffers)
		{
			throw Diagnostics::Error("Could not normalize SPIR-V descriptor binding '" + remap->Name + "'.");
		}

		bindings.push_back(&binding);
	}

	// Match descriptor order after parsing the normalized binary without parsing it again.
	std::ranges::sort(
		bindings,
		{},
		[](const auto* binding)
		{
			auto key = std::tie(binding->binding, binding->spirv_id);
			return key;
		});

	ShaderReflection reflection;
	ReflectDescriptorBindings(bindings, reflection);
	ReflectPushConstants(module, reflection);

	const auto code = owner.GetCode();
	auto* const bytecodeData = bytecode.data();
	const auto bytecodeSize = bytecode.size();
	std::memcpy(bytecodeData, code, bytecodeSize);

	return reflection;
}
