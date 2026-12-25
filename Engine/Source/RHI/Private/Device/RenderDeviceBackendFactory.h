// Declares the per-backend factories that build the device resources for one window.
#pragma once

#include "RHI/Public/Interop/RhiInterposerHooks.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"

#include <memory>

class RhiDeviceResources;
class Window;

std::unique_ptr<RhiDeviceResources> CreateD3D12DeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept;
std::unique_ptr<RhiDeviceResources> CreateVulkanDeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept;
