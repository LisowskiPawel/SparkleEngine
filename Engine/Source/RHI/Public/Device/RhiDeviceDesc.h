#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"
class RhiExternalCapture;

struct RhiDeviceDesc final
{
	RhiBackendApi BackendApi = RhiBackendApi::Unknown;
	RhiInterposerHooks InterposerHooks;
	#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	RhiExternalCapture* ExternalCapture = nullptr;
	#endif
};
