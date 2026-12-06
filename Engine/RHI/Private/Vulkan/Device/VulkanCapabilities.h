#pragma once

#include "Core/RhiCapabilities.h"

class VulkanRhi;
class VulkanSwapChain;
class RenderDiagnostics;

RhiCapabilities BuildVulkanCapabilities(VulkanRhi& rhi, VulkanSwapChain& swapChain, const RenderDiagnostics& diagnostics, bool bHasCommandRecordingContext) noexcept;
