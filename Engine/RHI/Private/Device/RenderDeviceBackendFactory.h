#pragma once

#include "Interop/RhiInterposerHooks.h"
#include "Presentation/RhiPresentationDefaults.h"

#include <memory>

class RenderDeviceServices;
class Window;
struct RhiDeviceLaunch;

std::unique_ptr<RenderDeviceServices> CreateRenderDeviceBackend(Window& window, const RhiDeviceLaunch& launch) noexcept;

std::unique_ptr<RenderDeviceServices> CreateD3D12RenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept;
std::unique_ptr<RenderDeviceServices> CreateVulkanRenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration) noexcept;
