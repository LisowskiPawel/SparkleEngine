#pragma once

#include "RHI/Public/RHIAPI.h"

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING

#include "RHI/Public/Core/RhiBackendApi.h"

class SPARKLE_RHI_API RhiGpuCrash final
{
public:
	explicit RhiGpuCrash(RhiBackendApi api);
	~RhiGpuCrash();
	RhiGpuCrash(const RhiGpuCrash&) = delete;
	RhiGpuCrash& operator=(const RhiGpuCrash&) = delete;
};

// Device-loss reports need scopes even when no marker consumer is active.
SPARKLE_RHI_API bool RhiRequiresBaselineDiagnosticScopes() noexcept;

#else

inline bool RhiRequiresBaselineDiagnosticScopes() noexcept { return false; }

#endif
