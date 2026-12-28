// Swap chain buffer counts and the number of frames that can be in flight.

#include "Presentation/RhiPresentationSettings.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"

#include <format>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_presentationSettingsLogger, "RHI.Presentation");

// A DXGI flip-model swap chain needs at least two buffers.
static constexpr std::uint32_t kMinBackBufferCount = 2u;
static constexpr std::uint32_t kMaxBackBufferCount = 3u;

ConsoleVariable<std::uint32_t> CVarBackBufferCount("r.Rhi.Presentation.BackBufferCount", 3u, "Swap chain image count. Supported values are 2 and 3; recreate the renderer to apply.");

ConsoleVariable<std::uint32_t> CVarMaximumFramesInFlight(
	"r.Rhi.Presentation.MaximumFramesInFlight",
	2u,
	"Maximum submitted frames awaiting GPU retirement. Supported values are 1 through 3 and cannot exceed r.Rhi.Presentation.BackBufferCount; recreate the "
	"renderer to apply.");

void RequireUsablePresentationSettings(const RhiDeviceDesc& desc) noexcept
{
	const std::uint32_t backBufferCount = CVarBackBufferCount.Get();
	const std::uint32_t maximumFramesInFlight = CVarMaximumFramesInFlight.Get();

	std::string failureMessage;
	const bool bInvalidBufferCount = backBufferCount < kMinBackBufferCount || backBufferCount > kMaxBackBufferCount;
	if (bInvalidBufferCount)
	{
		failureMessage = std::format("r.Rhi.Presentation.BackBufferCount={} is outside the DXGI flip-model and Sparkle presentation range [2, 3].", backBufferCount);
	}
	else
	{
		const bool bInvalidFrameLimit = maximumFramesInFlight == 0 || maximumFramesInFlight > kRhiMaxFrameSlotCount;
		if (bInvalidFrameLimit)
		{
			failureMessage = std::format("r.Rhi.Presentation.MaximumFramesInFlight={} is outside the supported range [1, 3].", maximumFramesInFlight);
		}
		else
		{
			const bool bMaximumFramesInFlightAboveLimit = maximumFramesInFlight > backBufferCount;
			if (bMaximumFramesInFlightAboveLimit)
			{
				failureMessage = std::format("r.Rhi.Presentation.MaximumFramesInFlight={} exceeds r.Rhi.Presentation.BackBufferCount={}.", maximumFramesInFlight, backBufferCount);
			}
			else
			{
				const bool bMaximumFramesInFlightBelowLimit = maximumFramesInFlight < desc.MinimumFramesInFlight;
				if (bMaximumFramesInFlightBelowLimit)
				{
					failureMessage = std::format(
						"r.Rhi.Presentation.MaximumFramesInFlight={} is below the {} frames in flight the device's client requires.",
						maximumFramesInFlight,
						desc.MinimumFramesInFlight);
				}
			}
		}
	}

	const bool bFailureMessageEmpty = failureMessage.empty();
	if (!bFailureMessageEmpty)
	{
		Diagnostics::Fatal(g_presentationSettingsLogger, __FILE__, __LINE__, failureMessage);
	}
}
