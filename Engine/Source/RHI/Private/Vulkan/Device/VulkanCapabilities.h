// Reports what the Vulkan device supports in neutral terms.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"

class VulkanDevice;

RhiAdapterIdentity BuildVulkanAdapterIdentity(const VulkanDevice& device);
RhiCapabilities BuildVulkanCapabilities(VulkanDevice& device, std::uint32_t maximumFramesInFlight) noexcept;
