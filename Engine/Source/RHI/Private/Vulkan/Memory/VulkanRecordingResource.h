// What a recording thread needs to know about a Vulkan resource.

#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <cstdint>

enum class VulkanGpuAllocationResourceKind : std::uint8_t
{
	Unknown,
	Buffer,
	Image,
};

struct VulkanRecordingResource final
{
	VkBuffer Buffer = VK_NULL_HANDLE;
	VkImage Image = VK_NULL_HANDLE;
	VkAccelerationStructureKHR AccelerationStructure = VK_NULL_HANDLE;
	VkDeviceAddress AccelerationStructureAddress = 0;
	VkDeviceAddress BufferDeviceAddress = 0;
	std::uint64_t ResourceSizeInBytes = 0;
	VkFormat Format = VK_FORMAT_UNDEFINED;
	VkExtent3D Extent = {};
	VkImageAspectFlags AspectMask = 0;
	VkFlags Usage = 0;
	VkAccelerationStructureTypeKHR AccelerationStructureType = VK_ACCELERATION_STRUCTURE_TYPE_MAX_ENUM_KHR;
	VulkanGpuAllocationResourceKind ResourceKind = VulkanGpuAllocationResourceKind::Unknown;
};
