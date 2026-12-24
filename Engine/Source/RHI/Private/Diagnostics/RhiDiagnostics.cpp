#include "RHI/Public/Diagnostics/RhiDiagnostics.h"

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif

RenderDiagnostics::~RenderDiagnostics() noexcept = default;

bool RenderDiagnostics::RequiresBaselineScopes() const noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	return GpuCrashSession::Current() != nullptr;
	#else
	return false;
	#endif
}
