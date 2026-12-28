// Owns the Vulkan pipeline layout that a pipeline and its descriptor sets share.

#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <string_view>

class RhiBindingLayout;
class VulkanDevice;

class VulkanPipelineLayout final
{
public:
	VulkanPipelineLayout(VulkanDevice& device, const RhiBindingLayout* bindingLayout, std::string_view debugName);
	~VulkanPipelineLayout() noexcept;

	VulkanPipelineLayout(const VulkanPipelineLayout&) = delete;
	VulkanPipelineLayout& operator=(const VulkanPipelineLayout&) = delete;

	VkPipelineLayout Get() const noexcept { return m_layout; }

private:
	VkDevice m_device;
	VkPipelineLayout m_layout = VK_NULL_HANDLE;
};
