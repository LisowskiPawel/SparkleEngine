#pragma once

#include "../RHIAPI.h"

#include <cstdint>
#include <filesystem>

enum class RhiGpuCrashMode : std::uint8_t
{
	Off,
	Aftermath
};

struct RhiGpuCrashLaunch final
{
	RhiGpuCrashMode Mode = RhiGpuCrashMode::Off;
	std::filesystem::path ShaderExport;
};

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING

  #include "../Core/RhiBackendApi.h"

class GpuCrashSession;

class SPARKLE_RHI_API RhiGpuCrash final
{
public:
	RhiGpuCrash(ERhiBackendApi api, const RhiGpuCrashLaunch& launch);
	~RhiGpuCrash();
	RhiGpuCrash(const RhiGpuCrash&) = delete;
	RhiGpuCrash& operator=(const RhiGpuCrash&) = delete;

private:
	GpuCrashSession* m_session = nullptr;
};

#endif
