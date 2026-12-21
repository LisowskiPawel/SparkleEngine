#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <span>

struct CompiledBinding;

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
	void Write(VkDevice device, VkDescriptorSet descriptorSet, const CompiledBinding& binding, std::span<const VulkanDescriptorEntry> entries) noexcept;
}
