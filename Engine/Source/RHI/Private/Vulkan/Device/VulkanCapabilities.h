#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"

class VulkanDevice;
class VulkanSwapChain;
struct VulkanAdapterInfo;

RhiAdapterIdentity BuildVulkanAdapterIdentity(const VulkanAdapterInfo& adapter);
RhiCapabilities BuildVulkanCapabilities(VulkanDevice& device, VulkanSwapChain& swapChain) noexcept;
