#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"

class VulkanRhi;
class VulkanSwapChain;

RhiCapabilities BuildVulkanCapabilities(VulkanRhi& rhi, VulkanSwapChain& swapChain) noexcept;
