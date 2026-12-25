#include "Vulkan/Pipeline/VulkanBindingLayout.h"

#include "Bindings/RhiShaderBindingReflection.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayout.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Device/VulkanDevice.h"

#include <algorithm>
#include <cassert>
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
	VkDevice nativeDevice,
	const ShaderParameterLayout& parameterLayout,
	std::vector<VkDescriptorSetLayout> descriptorSetLayouts,
	std::vector<std::vector<VkDescriptorPoolSize>> descriptorSetRequirements,
	std::vector<RhiBindingLayoutItem> bindings) noexcept :
	RhiBindingLayout(parameterLayout, std::move(bindings)),
	m_device(nativeDevice),
	m_descriptorSetLayouts(std::move(descriptorSetLayouts)),
	m_descriptorSetRequirements(std::move(descriptorSetRequirements))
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

static void DeclareDescriptorBinding(VulkanDevice& device, const RhiBindingLayoutItem& binding, std::map<std::uint32_t, std::vector<PendingDescriptorBinding>>& descriptorBindingsBySet)
{
	const VkDescriptorType descriptorType = VulkanTypeConversions::ToVkDescriptorType(binding.SemanticKind);
	if (descriptorType == VK_DESCRIPTOR_TYPE_MAX_ENUM)
	{
		return;
	}

	const bool bPartiallyBound = binding.DescriptorCount > 1u && device.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays;

	const bool bImmutableSampler = binding.Type == RhiBindingType::ImmutableSampler;
	const VkDescriptorSetLayoutBinding nativeBinding{
		.binding = binding.BindingPoint.Binding,
		.descriptorType = descriptorType,
		.descriptorCount = binding.DescriptorCount,
		.stageFlags = VulkanTypeConversions::ToVkShaderStages(binding.VisibilityMask),
		.pImmutableSamplers = bImmutableSampler ? &device.GetImmutableSampler(binding.Sampler) : nullptr
	};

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

static VkDescriptorSetLayout CreateNativeDescriptorSetLayout(VkDevice nativeDevice, std::span<const VkDescriptorSetLayoutBinding> bindings, std::span<const VkDescriptorBindingFlags> bindingFlags = {})
{
	const bool bHasBindingFlags = std::ranges::any_of(bindingFlags, [](VkDescriptorBindingFlags flags) noexcept { return flags != 0; });
	const VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsCreateInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
		.pNext = nullptr,
		.bindingCount = static_cast<std::uint32_t>(bindingFlags.size()),
		.pBindingFlags = bindingFlags.data()
	};

	const VkDescriptorSetLayoutCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.pNext = bHasBindingFlags ? static_cast<const void*>(&bindingFlagsCreateInfo) : nullptr,
		.flags = 0,
		.bindingCount = static_cast<std::uint32_t>(bindings.size()),
		.pBindings = bindings.data()
	};

	VkDescriptorSetLayout layout = VK_NULL_HANDLE;
	const VkResult result = vkCreateDescriptorSetLayout(nativeDevice, &createInfo, nullptr, &layout);
	VulkanResult::RequireSuccess(result, "vkCreateDescriptorSetLayout", g_vulkanBindingLayoutLogger);
	return layout;
}

static void CreateDescriptorSetLayouts(
	VulkanDevice& device,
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

		descriptorSetLayouts[setIndex] = CreateNativeDescriptorSetLayout(device.GetNativeDevice(), nativeBindings, nativeBindingFlags);
	}
}

static void CreateMissingDescriptorSetLayouts(VulkanDevice& device, std::vector<VkDescriptorSetLayout>& descriptorSetLayouts)
{
	for (VkDescriptorSetLayout& descriptorSetLayout : descriptorSetLayouts)
	{
		if (descriptorSetLayout == VK_NULL_HANDLE)
		{
			descriptorSetLayout = CreateNativeDescriptorSetLayout(device.GetNativeDevice(), {});
		}
	}
}

std::unique_ptr<VulkanBindingLayout> CompileVulkanBindingLayout(VulkanDevice& device, const RhiBindingLayoutDesc& desc)
{
	auto bindings = CompileReflectedBindings(desc, 1);
	std::map<std::uint32_t, std::vector<PendingDescriptorBinding>> descriptorBindingsBySet;
	for (const RhiBindingLayoutItem& binding : bindings)
	{
		DeclareDescriptorBinding(device, binding, descriptorBindingsBySet);
	}
	std::vector<VkDescriptorSetLayout> descriptorSetLayouts;
	std::vector<std::vector<VkDescriptorPoolSize>> descriptorSetRequirements;
	CreateDescriptorSetLayouts(device, descriptorBindingsBySet, descriptorSetLayouts, descriptorSetRequirements);

	CreateMissingDescriptorSetLayouts(device, descriptorSetLayouts);

	return std::make_unique<VulkanBindingLayout>(
		device.GetNativeDevice(),
		*desc.ParameterLayout,
		std::move(descriptorSetLayouts),
		std::move(descriptorSetRequirements),
		std::move(bindings));
}
