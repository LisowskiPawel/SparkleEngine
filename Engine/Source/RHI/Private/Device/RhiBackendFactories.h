// Declares the per-backend factories that build the device resources for one window.

#pragma once

#include <memory>

class RhiDeviceResources;
class Window;
struct RhiDeviceDesc;

std::unique_ptr<RhiDeviceResources> CreateD3D12DeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept;
std::unique_ptr<RhiDeviceResources> CreateVulkanDeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept;
