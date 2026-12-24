#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"

#include <cstdint>

RhiInterposerHooks InitializeSharedStreamlineRuntime(ERhiBackendApi backendApi);
void ShutdownSharedStreamlineRuntime() noexcept;
void SetSharedStreamlineFrameMarker(ERhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept;
