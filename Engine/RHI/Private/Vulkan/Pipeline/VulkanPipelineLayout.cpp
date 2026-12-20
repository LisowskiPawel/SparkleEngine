#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Pipeline/VulkanPipelineLayout.h"

#include "Vulkan/Core/VulkanResult.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Diagnostics/VulkanDebugNames.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"

#include <format>
#include <span>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanPipelineLayoutLogger, "RHI.Vulkan.PipelineLayout");

VulkanPipelineLayout::VulkanPipelineLayout(VulkanRhi& rhi, const RenderBindingLayout* bindingLayout, std::string_view debugName) :
    m_device(rhi.GetDevice())
{
	std::span<const VkDescriptorSetLayout> descriptorSetLayouts;
	std::span<const VkPushConstantRange> pushConstantRanges;
	if (bindingLayout != nullptr)
	{
		const auto& nativeLayout = static_cast<const VulkanBindingLayout&>(*bindingLayout);
		descriptorSetLayouts = nativeLayout.GetDescriptorSetLayouts();
		pushConstantRanges = nativeLayout.GetPushConstantRanges();
	}

	const std::string layoutName = std::format("{} Layout", debugName);
	const VkPipelineLayoutCreateInfo createInfo{
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
	    .setLayoutCount = static_cast<std::uint32_t>(descriptorSetLayouts.size()),
	    .pSetLayouts = descriptorSetLayouts.data(),
	    .pushConstantRangeCount = static_cast<std::uint32_t>(pushConstantRanges.size()),
	    .pPushConstantRanges = pushConstantRanges.data()};

	const VkResult result = vkCreatePipelineLayout(m_device, &createInfo, nullptr, &m_layout);
	if (!VulkanResult::Succeeded(result))
	{
		const std::string nativeFailure = VulkanResult::FormatFailure("vkCreatePipelineLayout", result);
		const auto failureMessage = std::format("Failed to create Vulkan pipeline layout '{}': {}", debugName, nativeFailure);
		Diagnostics::Fatal(g_vulkanPipelineLayoutLogger, __FILE__, __LINE__, failureMessage);
	}

	VulkanDebugNames::SetObjectName(rhi.GetSetDebugUtilsObjectName(), m_device, VK_OBJECT_TYPE_PIPELINE_LAYOUT, reinterpret_cast<std::uint64_t>(m_layout), layoutName);
}

VulkanPipelineLayout::~VulkanPipelineLayout() noexcept
{
	vkDestroyPipelineLayout(m_device, m_layout, nullptr);
}
