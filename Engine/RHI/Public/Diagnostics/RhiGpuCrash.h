#pragma once

#include "../RHIAPI.h"

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING

#include "../Core/RhiBackendApi.h"

class SPARKLE_RHI_API RhiGpuCrash final
{
public:
	explicit RhiGpuCrash(ERhiBackendApi api);
	~RhiGpuCrash();
	RhiGpuCrash(const RhiGpuCrash&) = delete;
	RhiGpuCrash& operator=(const RhiGpuCrash&) = delete;
};

#endif
