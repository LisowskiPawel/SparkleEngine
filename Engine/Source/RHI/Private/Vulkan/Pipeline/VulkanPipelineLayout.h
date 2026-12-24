#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <string_view>

class RenderBindingLayout;
class VulkanRhi;

class VulkanPipelineLayout final
{
public:
	VulkanPipelineLayout(VulkanRhi& rhi, const RenderBindingLayout* bindingLayout, std::string_view debugName);
	~VulkanPipelineLayout() noexcept;

	VulkanPipelineLayout(const VulkanPipelineLayout&) = delete;
	VulkanPipelineLayout& operator=(const VulkanPipelineLayout&) = delete;

	VkPipelineLayout Get() const noexcept { return m_layout; }

private:
	VkDevice m_device;
	VkPipelineLayout m_layout = VK_NULL_HANDLE;
};
