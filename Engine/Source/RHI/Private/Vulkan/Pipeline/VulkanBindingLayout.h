// Builds the descriptor set layouts that realize a binding layout in Vulkan.

#pragma once

#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "Vulkan/VulkanIncludes.h"

#include <memory>
#include <span>
#include <vector>

class VulkanDevice;

class VulkanBindingLayout final : public RhiBindingLayout
{
public:
	VulkanBindingLayout(
		VkDevice nativeDevice,
		std::vector<VkDescriptorSetLayout> descriptorSetLayouts,
		std::vector<std::vector<VkDescriptorPoolSize>> descriptorSetRequirements,
		std::vector<RhiBindingLayoutItem> bindings) noexcept;
	~VulkanBindingLayout() noexcept override;

	VulkanBindingLayout(const VulkanBindingLayout&) = delete;
	VulkanBindingLayout& operator=(const VulkanBindingLayout&) = delete;
	VulkanBindingLayout(VulkanBindingLayout&&) = delete;
	VulkanBindingLayout& operator=(VulkanBindingLayout&&) = delete;

	const std::vector<VkDescriptorSetLayout>& GetDescriptorSetLayouts() const noexcept { return m_descriptorSetLayouts; }

	std::span<const VkDescriptorPoolSize> GetDescriptorSetRequirements(std::uint32_t setIndex) const noexcept;

private:
	VkDevice m_device = VK_NULL_HANDLE;

	std::vector<VkDescriptorSetLayout> m_descriptorSetLayouts;
	std::vector<std::vector<VkDescriptorPoolSize>> m_descriptorSetRequirements;
};

std::unique_ptr<VulkanBindingLayout> CompileVulkanBindingLayout(VulkanDevice& device, const RhiBindingLayoutDesc& desc);
