// The process-wide Streamline runtime: its lifetime and the frame events it must be told about.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"

#include <cstdint>

RhiInterposerHooks InitializeSharedStreamlineRuntime(RhiBackendApi backendApi);
void ShutdownSharedStreamlineRuntime() noexcept;
void SetSharedStreamlineFrameMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept;
