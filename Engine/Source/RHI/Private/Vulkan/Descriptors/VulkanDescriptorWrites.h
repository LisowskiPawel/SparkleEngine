#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <span>

class VulkanDevice;
struct RhiBindingLayoutItem;

struct VulkanDescriptorEntry final
{
	VkDescriptorType Type = VK_DESCRIPTOR_TYPE_MAX_ENUM;

	union
	{
		VkDescriptorImageInfo Image = {};
		VkDescriptorBufferInfo Buffer;
		VkAccelerationStructureKHR AccelerationStructure;
	};
};

namespace VulkanDescriptorWrites
{
	void Write(const VulkanDevice& device, VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, std::span<const VulkanDescriptorEntry> entries) noexcept;
}
