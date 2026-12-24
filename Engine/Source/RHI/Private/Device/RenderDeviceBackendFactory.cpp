#include "Device/RenderDeviceBackendFactory.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#include "RHI/Public/CVars/RhiCVars.h"
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#include "RHI/Public/Device/RenderDeviceServices.h"

#include <format>
#include <string>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderDeviceServicesLogger, "RHI.Services");

[[noreturn]] static void FailCreation(std::string_view message) noexcept
{
	Diagnostics::Fatal(g_renderDeviceServicesLogger, __FILE__, __LINE__, message);
}

[[noreturn]] static void FailUnsupportedBackend(ERhiBackendApi api) noexcept
{
	FailCreation(std::string("RHI backend '") + RhiBackendApiToString(api) + "' is not available in this RenderDeviceServices build.");
}

static RhiPresentationConfiguration ResolvePresentationConfiguration() noexcept
{
	const RhiPresentationConfiguration configuration{.BackBufferCount = CVarBackBufferCount.Get(), .MaximumFramesInFlight = CVarMaximumFramesInFlight.Get()};
	if (configuration.BackBufferCount < RhiPresentationDefaults::MinBackBufferCount || configuration.BackBufferCount > RhiPresentationDefaults::MaxBackBufferCount)
	{
		const std::string failureMessage = std::format("r.BackBufferCount={} is outside the DXGI flip-model and Sparkle presentation range [2, 3].", configuration.BackBufferCount);

		FailCreation(failureMessage);
	}
	if (configuration.MaximumFramesInFlight < RhiPresentationDefaults::MinFramesInFlight || configuration.MaximumFramesInFlight > RhiPresentationDefaults::MaxFramesInFlight)
	{
		const std::string failureMessage = std::format("r.MaximumFramesInFlight={} is outside the supported range [1, 3].", configuration.MaximumFramesInFlight);
		FailCreation(failureMessage);
	}
	if (configuration.MaximumFramesInFlight > configuration.BackBufferCount)
	{
		const std::string failureMessage = std::format("r.MaximumFramesInFlight={} exceeds r.BackBufferCount={}.", configuration.MaximumFramesInFlight, configuration.BackBufferCount);
		FailCreation(failureMessage);
	}
	return configuration;
}

std::unique_ptr<RenderDeviceServices> CreateRenderDeviceBackend(Window& window, const RhiDeviceLaunch& launch) noexcept
{
	const auto presentationConfiguration = ResolvePresentationConfiguration();
	const ERhiBackendApi backendApi = launch.BackendApi;
	const RhiInterposerHooks interposerHooks = launch.InterposerHooks;
	switch (backendApi)
	{
		case ERhiBackendApi::D3D12:
			return CreateD3D12RenderDeviceServices(window, presentationConfiguration, interposerHooks);
		case ERhiBackendApi::Vulkan:
			if (static_cast<bool>(interposerHooks))
			{
				FailCreation("Vulkan device creation received interposer hooks that only the D3D12 bridge implements.");
			}
			return CreateVulkanRenderDeviceServices(window, presentationConfiguration);
		case ERhiBackendApi::Unknown:
		default:
			FailUnsupportedBackend(backendApi);
	}
}
