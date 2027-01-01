// Creates the Vulkan command pools and buffers that the command recording context reuses.

#pragma once

#include "Commands/CommandRecordingContext.h"

class VulkanDescriptorAllocator;
class VulkanDevice;
class VulkanGpuMemoryAllocator;

class VulkanCommandRecordingContext final : public CommandRecordingContext
{
public:
	VulkanCommandRecordingContext(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const VulkanDescriptorAllocator& descriptorAllocator, std::uint32_t maximumFramesInFlight) noexcept;
};
