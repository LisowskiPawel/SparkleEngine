#pragma once

#include "Core/RhiCapabilities.h"

class VulkanRhi;
class VulkanSwapChain;

RhiCapabilities BuildVulkanCapabilities(VulkanRhi& rhi, VulkanSwapChain& swapChain, bool bHasCommandRecordingContext) noexcept;
