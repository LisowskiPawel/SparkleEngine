#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Pipeline/VulkanBindingLayout.h"

#include "Bindings/RhiShaderBindingReflection.h"
#include "ShaderParameters/PassParameterLayout.h"
#include "Vulkan/Core/VulkanResult.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Device/VulkanRhi.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <format>
#include <map>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanBindingLayoutLogger, "RHI.Vulkan.BindingLayout");

struct PendingDescriptorBinding final
{
	VkDescriptorSetLayoutBinding Binding = {};
	VkDescriptorBindingFlags BindingFlags = 0;
	VkSampler ImmutableSampler = VK_NULL_HANDLE;
};

static CompiledBindingType ToCompiledBindingType(const PassParameterDesc& parameter, bool bInlineUniformDataAsPushConstants) noexcept
{
	switch (parameter.Kind)
	{
		case ShaderParameterSemanticKind::UniformData:
			return bInlineUniformDataAsPushConstants ? CompiledBindingType::PushConstants : CompiledBindingType::ConstantBuffer;
		case ShaderParameterSemanticKind::ReadTexture:
		case ShaderParameterSemanticKind::ReadBuffer:
			return CompiledBindingType::ReadOnlyResourceTable;
		case ShaderParameterSemanticKind::RWTexture:
		case ShaderParameterSemanticKind::RWBuffer:
			return CompiledBindingType::ReadWriteResourceTable;
		case ShaderParameterSemanticKind::SamplerSet:
			return parameter.bBindSamplerTable ? CompiledBindingType::SamplerTable : CompiledBindingType::ImmutableSampler;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return CompiledBindingType::AccelerationStructure;
		default:
			return CompiledBindingType::ReadOnlyResourceTable;
	}
}

static VkSampler CreateImmutableSampler(VulkanRhi& rhi) noexcept
{
	const VkSamplerCreateInfo createInfo{
	    .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .magFilter = VK_FILTER_LINEAR,
	    .minFilter = VK_FILTER_LINEAR,
	    .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
	    .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	    .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	    .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	    .mipLodBias = 0.0f,
	    .anisotropyEnable = VK_FALSE,
	    .maxAnisotropy = 1.0f,
	    .compareEnable = VK_FALSE,
	    .compareOp = VK_COMPARE_OP_ALWAYS,
	    .minLod = 0.0f,
	    .maxLod = VK_LOD_CLAMP_NONE,
	    .borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK,
	    .unnormalizedCoordinates = VK_FALSE};

	VkSampler sampler = VK_NULL_HANDLE;
	const VkResult result = vkCreateSampler(rhi.GetDevice(), &createInfo, nullptr, &sampler);
	if (!VulkanResult::Succeeded(result))
	{
		const auto failureMessage = VulkanResult::FormatFailure("vkCreateSampler", result);
		Diagnostics::Fatal(g_vulkanBindingLayoutLogger, __FILE__, __LINE__, failureMessage);
	}
	return sampler;
}

static void UpsertDescriptorBinding(
    VulkanRhi& rhi,
    std::vector<PendingDescriptorBinding>& descriptorBindings,
    VkDescriptorSetLayoutBinding binding,
    VkDescriptorBindingFlags bindingFlags,
    bool bImmutableSampler) noexcept
{
	for (PendingDescriptorBinding& existingBinding : descriptorBindings)
	{
		if (existingBinding.Binding.binding == binding.binding && existingBinding.Binding.descriptorType == binding.descriptorType)
		{
			existingBinding.Binding.descriptorCount = std::max(existingBinding.Binding.descriptorCount, binding.descriptorCount);
			existingBinding.Binding.stageFlags |= binding.stageFlags;
			existingBinding.BindingFlags |= bindingFlags;
			return;
		}
	}

	PendingDescriptorBinding pendingBinding{.Binding = binding, .BindingFlags = bindingFlags};
	if (bImmutableSampler)
	{
		pendingBinding.ImmutableSampler = CreateImmutableSampler(rhi);
	}
	descriptorBindings.push_back(pendingBinding);
}

static VkDescriptorType ToVkDescriptorType(ShaderParameterSemanticKind semanticKind) noexcept
{
	switch (semanticKind)
	{
		case ShaderParameterSemanticKind::UniformData:
			return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		case ShaderParameterSemanticKind::ReadTexture:
			return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		case ShaderParameterSemanticKind::ReadBuffer:
			return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		case ShaderParameterSemanticKind::RWTexture:
			return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		case ShaderParameterSemanticKind::RWBuffer:
			return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		case ShaderParameterSemanticKind::SamplerSet:
			return VK_DESCRIPTOR_TYPE_SAMPLER;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;

		default:
			return VK_DESCRIPTOR_TYPE_MAX_ENUM;
	}
}

VulkanBindingLayout::VulkanBindingLayout(
    VkDevice device,
    const PassParameterLayout& parameterLayout,
    std::vector<VkDescriptorSetLayout> descriptorSetLayouts,
    std::vector<std::vector<VkDescriptorPoolSize>> descriptorSetRequirements,
    std::vector<VkSampler> immutableSamplers,
    std::vector<VkPushConstantRange> pushConstantRanges,
    std::vector<CompiledBinding> bindings,
    std::vector<std::string> bindingNames) noexcept :
    RenderBindingLayout(parameterLayout, std::move(bindings), std::move(bindingNames)),
    m_device(device),
    m_descriptorSetLayouts(std::move(descriptorSetLayouts)),
    m_descriptorSetRequirements(std::move(descriptorSetRequirements)),
    m_immutableSamplers(std::move(immutableSamplers)),
    m_pushConstantRanges(std::move(pushConstantRanges))
{
}

std::span<const VkDescriptorPoolSize> VulkanBindingLayout::GetDescriptorSetRequirements(std::uint32_t setIndex) const noexcept
{
	assert(setIndex < m_descriptorSetRequirements.size());
	return m_descriptorSetRequirements[setIndex];
}

VulkanBindingLayout::~VulkanBindingLayout() noexcept
{
	if (m_device == VK_NULL_HANDLE)
	{
		return;
	}

	for (VkDescriptorSetLayout descriptorSetLayout : m_descriptorSetLayouts)
	{
		if (descriptorSetLayout != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorSetLayout(m_device, descriptorSetLayout, nullptr);
		}
	}
	for (VkSampler sampler : m_immutableSamplers)
	{
		if (sampler != VK_NULL_HANDLE)
		{
			vkDestroySampler(m_device, sampler, nullptr);
		}
	}
}

static CompiledBinding CompileParameterBinding(
    const RenderBindingLayoutCompileDesc& desc,
    const PassParameterDesc& parameter,
    std::uint32_t parameterIndex,
    const char* bindingName)
{
	const std::vector<RhiReflectedBindingLocation> reflectedLocations = ResolveShaderBindingLocations(desc.Shaders, *desc.ParameterLayout, bindingName, parameter.Kind);
	if (reflectedLocations.size() != 1u)
	{
		const auto failureMessage = std::format("Vulkan shader parameter '{}' resolves to {} distinct descriptor locations.", bindingName, reflectedLocations.size());
		Diagnostics::Fatal(g_vulkanBindingLayoutLogger, __FILE__, __LINE__, failureMessage);
	}

	const RhiReflectedBindingLocation& location = reflectedLocations.front();
	return CompiledBinding{
	    .Name = bindingName,
	    .Type = ToCompiledBindingType(parameter, desc.bInlineUniformDataAsPushConstants),
	    .SemanticKind = parameter.Kind,
	    .BindingPoint = location.BindingPoint,
	    .BindingIndex = parameterIndex,
	    .VisibilityMask = location.VisibilityMask,
	    .DescriptorCount = std::max(1u, parameter.ArrayCount),
	    .PushConstantCount = parameter.ValueSizeInBytes / sizeof(std::uint32_t)};
}

static void DeclareDescriptorBinding(
    VulkanRhi& rhi,
    const CompiledBinding& binding,
    std::map<std::uint32_t, std::vector<PendingDescriptorBinding>>& descriptorBindingsBySet)
{
	const VkDescriptorType descriptorType = ToVkDescriptorType(binding.SemanticKind);
	if (descriptorType == VK_DESCRIPTOR_TYPE_MAX_ENUM)
	{
		return;
	}

	const bool bPartiallyBound = binding.DescriptorCount > 1u;
	if (bPartiallyBound && !rhi.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays)
	{
		const auto failureMessage = std::format("Vulkan shader descriptor array '{}' cannot be partially bound on this device.", binding.Name);
		Diagnostics::Fatal(g_vulkanBindingLayoutLogger, __FILE__, __LINE__, failureMessage);
	}

	const VkDescriptorSetLayoutBinding nativeBinding{
	    .binding = binding.BindingPoint.Binding,
	    .descriptorType = descriptorType,
	    .descriptorCount = binding.DescriptorCount,
	    .stageFlags = VulkanTypeConversions::ToVkShaderStages(binding.VisibilityMask),
	    .pImmutableSamplers = nullptr};

	UpsertDescriptorBinding(
	    rhi,
	    descriptorBindingsBySet[binding.BindingPoint.Set],
	    nativeBinding,
	    bPartiallyBound ? VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT : 0u,
	    binding.Type == CompiledBindingType::ImmutableSampler);
}

static void CompileParameterBindings(
    VulkanRhi& rhi,
    const RenderBindingLayoutCompileDesc& desc,
    std::vector<CompiledBinding>& bindings,
    std::vector<std::string>& bindingNames,
    std::vector<VkPushConstantRange>& pushConstantRanges,
    std::map<std::uint32_t, std::vector<PendingDescriptorBinding>>& descriptorBindingsBySet)
{
	const auto& parameters = desc.ParameterLayout->GetParameters();
	for (std::size_t parameterIndex = 0; parameterIndex < parameters.size(); ++parameterIndex)
	{
		const PassParameterDesc& parameter = parameters[parameterIndex];
		if (parameter.Kind == ShaderParameterSemanticKind::RenderTarget || parameter.Kind == ShaderParameterSemanticKind::DepthTarget)
		{
			continue;
		}

		bindingNames.emplace_back(parameter.Name);
		const CompiledBinding compiledBinding = CompileParameterBinding(desc, parameter, static_cast<std::uint32_t>(parameterIndex), bindingNames.back().c_str());
		bindings.push_back(compiledBinding);

		if (compiledBinding.Type == CompiledBindingType::PushConstants)
		{
			pushConstantRanges.push_back(
			    VkPushConstantRange{.stageFlags = VulkanTypeConversions::ToVkShaderStages(compiledBinding.VisibilityMask), .offset = 0, .size = parameter.ValueSizeInBytes});

			continue;
		}

		DeclareDescriptorBinding(rhi, compiledBinding, descriptorBindingsBySet);
	}
}

static void CreateDescriptorSetLayouts(
    VulkanRhi& rhi,
    std::map<std::uint32_t, std::vector<PendingDescriptorBinding>>& descriptorBindingsBySet,
    std::vector<VkDescriptorSetLayout>& descriptorSetLayouts,
    std::vector<std::vector<VkDescriptorPoolSize>>& descriptorSetRequirements,
    std::vector<VkSampler>& immutableSamplers)
{
	for (auto& [setIndex, descriptorBindings] : descriptorBindingsBySet)
	{
		if (descriptorSetLayouts.size() <= setIndex)
		{
			descriptorSetLayouts.resize(static_cast<std::size_t>(setIndex) + 1u, VK_NULL_HANDLE);
			descriptorSetRequirements.resize(descriptorSetLayouts.size());
		}
		std::ranges::sort(descriptorBindings, [](const PendingDescriptorBinding& lhs, const PendingDescriptorBinding& rhs) { return lhs.Binding.binding < rhs.Binding.binding; });

		std::vector<VkDescriptorSetLayoutBinding> nativeBindings;
		std::vector<VkSampler> nativeImmutableSamplers;
		std::vector<VkDescriptorBindingFlags> nativeBindingFlags;
		nativeBindings.reserve(descriptorBindings.size());
		nativeImmutableSamplers.reserve(descriptorBindings.size());
		nativeBindingFlags.reserve(descriptorBindings.size());
		for (const PendingDescriptorBinding& descriptorBinding : descriptorBindings)
		{
			nativeBindings.push_back(descriptorBinding.Binding);
			auto& requirements = descriptorSetRequirements[setIndex];
			const auto requirement = std::ranges::find(requirements, descriptorBinding.Binding.descriptorType, &VkDescriptorPoolSize::type);
			if (requirement == requirements.end())
			{
				requirements.push_back({descriptorBinding.Binding.descriptorType, descriptorBinding.Binding.descriptorCount});
			}
			else
			{
				requirement->descriptorCount += descriptorBinding.Binding.descriptorCount;
			}
			nativeBindingFlags.push_back(descriptorBinding.BindingFlags);
			if (descriptorBinding.ImmutableSampler != VK_NULL_HANDLE)
			{
				nativeImmutableSamplers.push_back(descriptorBinding.ImmutableSampler);
				nativeBindings.back().pImmutableSamplers = &nativeImmutableSamplers.back();
			}
		}

		const bool bHasBindingFlags = std::any_of(nativeBindingFlags.begin(), nativeBindingFlags.end(), [](VkDescriptorBindingFlags flags) noexcept { return flags != 0; });

		const VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsCreateInfo{
		    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
		    .pNext = nullptr,
		    .bindingCount = static_cast<std::uint32_t>(nativeBindingFlags.size()),
		    .pBindingFlags = nativeBindingFlags.empty() ? nullptr : nativeBindingFlags.data()};

		const VkDescriptorSetLayoutCreateInfo createInfo{
		    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		    .pNext = bHasBindingFlags ? static_cast<const void*>(&bindingFlagsCreateInfo) : nullptr,
		    .flags = 0,
		    .bindingCount = static_cast<std::uint32_t>(nativeBindings.size()),
		    .pBindings = nativeBindings.data()};

		VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
		const VkResult result = vkCreateDescriptorSetLayout(rhi.GetDevice(), &createInfo, nullptr, &descriptorSetLayout);
		if (!VulkanResult::Succeeded(result))
		{
			const auto failureMessage = VulkanResult::FormatFailure("vkCreateDescriptorSetLayout", result);
			Diagnostics::Fatal(g_vulkanBindingLayoutLogger, __FILE__, __LINE__, failureMessage);
		}
		for (VkSampler sampler : nativeImmutableSamplers)
		{
			immutableSamplers.push_back(sampler);
		}
		descriptorSetLayouts[setIndex] = descriptorSetLayout;
	}
}

static void CreateMissingDescriptorSetLayouts(VulkanRhi& rhi, std::vector<VkDescriptorSetLayout>& descriptorSetLayouts)
{
	for (VkDescriptorSetLayout& descriptorSetLayout : descriptorSetLayouts)
	{
		if (descriptorSetLayout != VK_NULL_HANDLE)
		{
			continue;
		}

		const VkDescriptorSetLayoutCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .pNext = nullptr, .flags = 0, .bindingCount = 0, .pBindings = nullptr};
		const VkResult result = vkCreateDescriptorSetLayout(rhi.GetDevice(), &createInfo, nullptr, &descriptorSetLayout);
		if (!VulkanResult::Succeeded(result))
		{
			const auto failureMessage = VulkanResult::FormatFailure("vkCreateDescriptorSetLayout", result);
			Diagnostics::Fatal(g_vulkanBindingLayoutLogger, __FILE__, __LINE__, failureMessage);
		}
	}
}

std::unique_ptr<VulkanBindingLayout> CompileVulkanBindingLayout(VulkanRhi& rhi, const RenderBindingLayoutCompileDesc& desc)
{
	assert(desc.ParameterLayout != nullptr);
	assert(!desc.Shaders.empty());
	const std::vector<PassParameterDesc>& parameters = desc.ParameterLayout->GetParameters();
	std::vector<CompiledBinding> bindings;
	std::vector<std::string> bindingNames;
	std::vector<VkPushConstantRange> pushConstantRanges;
	std::map<std::uint32_t, std::vector<PendingDescriptorBinding>> descriptorBindingsBySet;
	std::vector<VkSampler> immutableSamplers;

	bindings.reserve(parameters.size());
	bindingNames.reserve(parameters.size());

	CompileParameterBindings(rhi, desc, bindings, bindingNames, pushConstantRanges, descriptorBindingsBySet);

	std::vector<VkDescriptorSetLayout> descriptorSetLayouts;
	std::vector<std::vector<VkDescriptorPoolSize>> descriptorSetRequirements;
	CreateDescriptorSetLayouts(rhi, descriptorBindingsBySet, descriptorSetLayouts, descriptorSetRequirements, immutableSamplers);

	CreateMissingDescriptorSetLayouts(rhi, descriptorSetLayouts);

	return std::make_unique<VulkanBindingLayout>(
	    rhi.GetDevice(),
	    *desc.ParameterLayout,
	    std::move(descriptorSetLayouts),
	    std::move(descriptorSetRequirements),
	    std::move(immutableSamplers),
	    std::move(pushConstantRanges),
	    std::move(bindings),
	    std::move(bindingNames));
}
