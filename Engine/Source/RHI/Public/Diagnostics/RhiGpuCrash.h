// Lets an application report GPU crashes for as long as it uses the graphics device.

#pragma once

#include "RHI/Public/RHIAPI.h"

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING

  #include "RHI/Public/Core/RhiBackendApi.h"

  #include <filesystem>

// Where a crash session writes its incidents and finds the cooked shaders it reports on.
struct RhiGpuCrashPaths final
{
	std::filesystem::path UserStateRoot;
	std::filesystem::path CookedShaderRoot;
	std::filesystem::path CookedShaderSymbolsRoot;
	std::filesystem::path GlobalShaderMap;
	std::filesystem::path CookedShaderLibrary;
};

class SPARKLE_RHI_API RhiGpuCrash final
{
public:
	RhiGpuCrash(RhiBackendApi api, const RhiGpuCrashPaths& paths);
	~RhiGpuCrash();
	RhiGpuCrash(const RhiGpuCrash&) = delete;
	RhiGpuCrash& operator=(const RhiGpuCrash&) = delete;
};

// Device-loss reports need scopes even when no marker consumer is active.
SPARKLE_RHI_API bool RhiRequiresBaselineDiagnosticScopes() noexcept;

#else

inline bool RhiRequiresBaselineDiagnosticScopes() noexcept
{
	return false;
}

#endif
