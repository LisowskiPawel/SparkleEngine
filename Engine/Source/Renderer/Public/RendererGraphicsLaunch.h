// The graphics choices a product makes once at start-up, before any rendering exists.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"

struct RendererGraphicsLaunch final
{
	RhiBackendApi BackendApi = RhiBackendApi::Unknown;
	bool bGpuCrashDebugging = false;
	#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	ExternalCaptureProvider CaptureProvider = ExternalCaptureProvider::None;
	#endif
};
