// Owns the process-wide lifetime of NVIDIA's frame-interposing SDK and the frame events it must be told about.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"

#include <cstdint>

RhiInterposerHooks InitializeStreamlineRuntime(RhiBackendApi backendApi);
void ShutdownStreamlineRuntime() noexcept;
void SetStreamlineFrameMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept;
