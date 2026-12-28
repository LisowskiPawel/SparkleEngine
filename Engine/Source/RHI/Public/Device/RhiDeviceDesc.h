// What a client asks for when it creates the graphics device.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"

#include <cstdint>

class RhiExternalCapture;

struct RhiDeviceDesc final
{
	RhiBackendApi BackendApi = RhiBackendApi::Unknown;
	RhiInterposerHooks InterposerHooks;

	// Device creation fails when r.Rhi.Presentation.MaximumFramesInFlight provides fewer frame slots than the client hands over at once.
	std::uint32_t MinimumFramesInFlight = 1;
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	RhiExternalCapture* ExternalCapture = nullptr;
#endif
};
