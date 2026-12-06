#pragma once

#include "Device/RenderDeviceBackendServices.h"
#include "Interop/RhiInterposerHooks.h"
#include "Presentation/RhiPresentationDefaults.h"

#include <memory>

class Window;
struct RhiDeviceLaunch;

std::unique_ptr<RenderDeviceBackendServices> CreateRenderDeviceBackend(Window& window, const RhiDeviceLaunch& launch) noexcept;

std::unique_ptr<RenderDeviceBackendServices> CreateD3D12RenderDeviceServices(
    Window& window,
    const RhiPresentationConfiguration& presentationConfiguration,
    RhiInterposerHooks interposerHooks) noexcept;
std::unique_ptr<RenderDeviceBackendServices> CreateVulkanRenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration) noexcept;
