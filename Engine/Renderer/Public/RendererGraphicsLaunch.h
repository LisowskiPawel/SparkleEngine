#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"
#include "RHI/Public/Diagnostics/RhiGpuCrash.h"

struct RendererGraphicsLaunch final
{
	ERhiBackendApi BackendApi = ERhiBackendApi::Unknown;
	RhiGpuCrashLaunch GpuCrash;
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	ExternalCaptureProvider CaptureProvider = ExternalCaptureProvider::None;
#endif
};
