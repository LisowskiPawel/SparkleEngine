// Owns the Vulkan pipeline layout that a pipeline and its descriptor sets share.

#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Pipeline/VulkanPipelineLayout.h"

#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"

#include <format>
#include <span>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanPipelineLayoutLogger, "RHI.Vulkan.PipelineLayout");

VulkanPipelineLayout::VulkanPipelineLayout(VulkanDevice& device, const RhiBindingLayout* bindingLayout, std::string_view debugName) :
	m_device(device.GetNativeDevice())
{
	std::span<const VkDescriptorSetLayout> descriptorSetLayouts;
	const bool bHasBindingLayout = bindingLayout != nullptr;
	if (bHasBindingLayout)
	{
		const auto& nativeLayout = static_cast<const VulkanBindingLayout&>(*bindingLayout);
		descriptorSetLayouts = nativeLayout.GetDescriptorSetLayouts();
	}

	const std::string layoutName = std::format("{} Layout", debugName);

	const VkPipelineLayoutCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = static_cast<std::uint32_t>(descriptorSetLayouts.size()),
		.pSetLayouts = descriptorSetLayouts.data()};

	const VkResult result = vkCreatePipelineLayout(m_device, &createInfo, nullptr, &m_layout);
	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(result);
	if (!bVulkanResultSucceeded)
	{
		const std::string nativeFailure = VulkanResult::FormatFailure("vkCreatePipelineLayout", result);
		const auto failureMessage = std::format("Failed to create Vulkan pipeline layout '{}': {}", debugName, nativeFailure);
		Diagnostics::Fatal(g_vulkanPipelineLayoutLogger, __FILE__, __LINE__, failureMessage);
	}

	device.SetObjectName(VK_OBJECT_TYPE_PIPELINE_LAYOUT, m_layout, layoutName);
}

VulkanPipelineLayout::~VulkanPipelineLayout() noexcept
{
	vkDestroyPipelineLayout(m_device, m_layout, nullptr);
}
