#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Pipeline/VulkanBindingLayout.h"

#include "Bindings/RhiShaderBindingReflection.h"
#include "ShaderParameters/PassParameterLayout.h"
#include "Vulkan/Core/VulkanResult.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Device/VulkanRhi.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <map>
#include <span>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanBindingLayoutLogger, "RHI.Vulkan.BindingLayout");

struct PendingDescriptorBinding final
{
	VkDescriptorSetLayoutBinding Binding = {};
	VkDescriptorBindingFlags BindingFlags = 0;
};

static void UpsertDescriptorBinding(
    std::vector<PendingDescriptorBinding>& descriptorBindings,
    VkDescriptorSetLayoutBinding binding,
    VkDescriptorBindingFlags bindingFlags) noexcept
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

	descriptorBindings.push_back({.Binding = binding, .BindingFlags = bindingFlags});
}

VulkanBindingLayout::VulkanBindingLayout(
    VkDevice device,
    const PassParameterLayout& parameterLayout,
    std::vector<VkDescriptorSetLayout> descriptorSetLayouts,
    std::vector<std::vector<VkDescriptorPoolSize>> descriptorSetRequirements,
    std::vector<VkPushConstantRange> pushConstantRanges,
    std::vector<CompiledBinding> bindings) noexcept :
    RenderBindingLayout(parameterLayout, std::move(bindings)),
    m_device(device),
    m_descriptorSetLayouts(std::move(descriptorSetLayouts)),
    m_descriptorSetRequirements(std::move(descriptorSetRequirements)),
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
}

static void DeclareDescriptorBinding(VulkanRhi& rhi, const CompiledBinding& binding, std::map<std::uint32_t, std::vector<PendingDescriptorBinding>>& descriptorBindingsBySet)
{
	const VkDescriptorType descriptorType = VulkanTypeConversions::ToVkDescriptorType(binding.SemanticKind);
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

	const bool bImmutableSampler = binding.Type == CompiledBindingType::ImmutableSampler;
	if (bImmutableSampler && binding.DescriptorCount != 1)
	{
		Diagnostics::Fatal(g_vulkanBindingLayoutLogger, __FILE__, __LINE__, "Vulkan immutable sampler bindings require exactly one sampler.");
	}
	const VkDescriptorSetLayoutBinding nativeBinding{
	    .binding = binding.BindingPoint.Binding,
	    .descriptorType = descriptorType,
	    .descriptorCount = binding.DescriptorCount,
	    .stageFlags = VulkanTypeConversions::ToVkShaderStages(binding.VisibilityMask),
	    .pImmutableSamplers = bImmutableSampler ? &rhi.GetImmutableSampler() : nullptr};

	UpsertDescriptorBinding(descriptorBindingsBySet[binding.BindingPoint.Set], nativeBinding, bPartiallyBound ? VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT : 0u);
}

static void AccumulateDescriptorRequirement(std::vector<VkDescriptorPoolSize>& requirements, const VkDescriptorSetLayoutBinding& binding)
{
	const auto requirement = std::ranges::find(requirements, binding.descriptorType, &VkDescriptorPoolSize::type);
	if (requirement == requirements.end())
	{
		requirements.push_back({binding.descriptorType, binding.descriptorCount});
		return;
	}

	requirement->descriptorCount += binding.descriptorCount;
}

static VkDescriptorSetLayout CreateNativeDescriptorSetLayout(VkDevice device, std::span<const VkDescriptorSetLayoutBinding> bindings, std::span<const VkDescriptorBindingFlags> bindingFlags = {})
{
	const bool bHasBindingFlags = std::ranges::any_of(bindingFlags, [](VkDescriptorBindingFlags flags) noexcept { return flags != 0; });
	const VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsCreateInfo{
	    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
	    .pNext = nullptr,
	    .bindingCount = static_cast<std::uint32_t>(bindingFlags.size()),
	    .pBindingFlags = bindingFlags.data()};

	const VkDescriptorSetLayoutCreateInfo createInfo{
	    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
	    .pNext = bHasBindingFlags ? static_cast<const void*>(&bindingFlagsCreateInfo) : nullptr,
	    .flags = 0,
	    .bindingCount = static_cast<std::uint32_t>(bindings.size()),
	    .pBindings = bindings.data()};

	VkDescriptorSetLayout layout = VK_NULL_HANDLE;
	const VkResult result = vkCreateDescriptorSetLayout(device, &createInfo, nullptr, &layout);
	VulkanResult::RequireSuccess(result, "vkCreateDescriptorSetLayout", g_vulkanBindingLayoutLogger);
	return layout;
}

static void CreateDescriptorSetLayouts(
    VulkanRhi& rhi,
    std::map<std::uint32_t, std::vector<PendingDescriptorBinding>>& descriptorBindingsBySet,
    std::vector<VkDescriptorSetLayout>& descriptorSetLayouts,
    std::vector<std::vector<VkDescriptorPoolSize>>& descriptorSetRequirements)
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
		std::vector<VkDescriptorBindingFlags> nativeBindingFlags;
		nativeBindings.reserve(descriptorBindings.size());
		nativeBindingFlags.reserve(descriptorBindings.size());
		for (const PendingDescriptorBinding& descriptorBinding : descriptorBindings)
		{
			nativeBindings.push_back(descriptorBinding.Binding);
			AccumulateDescriptorRequirement(descriptorSetRequirements[setIndex], descriptorBinding.Binding);
			nativeBindingFlags.push_back(descriptorBinding.BindingFlags);
		}

		descriptorSetLayouts[setIndex] = CreateNativeDescriptorSetLayout(rhi.GetDevice(), nativeBindings, nativeBindingFlags);
	}
}

static void CreateMissingDescriptorSetLayouts(VulkanRhi& rhi, std::vector<VkDescriptorSetLayout>& descriptorSetLayouts)
{
	for (VkDescriptorSetLayout& descriptorSetLayout : descriptorSetLayouts)
	{
		if (descriptorSetLayout == VK_NULL_HANDLE)
		{
			descriptorSetLayout = CreateNativeDescriptorSetLayout(rhi.GetDevice(), {});
		}
	}
}

std::unique_ptr<VulkanBindingLayout> CompileVulkanBindingLayout(VulkanRhi& rhi, const RenderBindingLayoutCompileDesc& desc)
{
	auto bindings = CompileReflectedBindings(desc, 1);
	std::vector<VkPushConstantRange> pushConstantRanges;
	std::map<std::uint32_t, std::vector<PendingDescriptorBinding>> descriptorBindingsBySet;
	for (CompiledBinding& binding : bindings)
	{
		if (binding.Type == CompiledBindingType::PushConstants)
		{
			const auto bytes = binding.PushConstantCount * static_cast<std::uint32_t>(sizeof(std::uint32_t));
			pushConstantRanges.push_back({.stageFlags = VulkanTypeConversions::ToVkShaderStages(binding.VisibilityMask), .offset = 0, .size = bytes});
			continue;
		}
		if (binding.Type == CompiledBindingType::SamplerTable && !binding.bBindSamplerTable)
		{
			binding.Type = CompiledBindingType::ImmutableSampler;
		}
		DeclareDescriptorBinding(rhi, binding, descriptorBindingsBySet);
	}
	std::vector<VkDescriptorSetLayout> descriptorSetLayouts;
	std::vector<std::vector<VkDescriptorPoolSize>> descriptorSetRequirements;
	CreateDescriptorSetLayouts(rhi, descriptorBindingsBySet, descriptorSetLayouts, descriptorSetRequirements);

	CreateMissingDescriptorSetLayouts(rhi, descriptorSetLayouts);

	return std::make_unique<VulkanBindingLayout>(
	    rhi.GetDevice(),
	    *desc.ParameterLayout,
	    std::move(descriptorSetLayouts),
	    std::move(descriptorSetRequirements),
	    std::move(pushConstantRanges),
	    std::move(bindings));
}
