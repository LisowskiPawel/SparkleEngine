#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"

class VulkanRhi;
class VulkanSwapChain;
struct VulkanAdapterInfo;

RhiAdapterIdentity BuildVulkanAdapterIdentity(const VulkanAdapterInfo& adapter);
RhiCapabilities BuildVulkanCapabilities(VulkanRhi& rhi, VulkanSwapChain& swapChain) noexcept;
