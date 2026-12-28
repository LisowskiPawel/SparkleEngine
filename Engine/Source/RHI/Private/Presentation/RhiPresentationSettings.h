// Swap chain buffer counts and the number of frames that can be in flight.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

struct RhiDeviceDesc;

extern ConsoleVariable<std::uint32_t> CVarBackBufferCount;
extern ConsoleVariable<std::uint32_t> CVarMaximumFramesInFlight;

// Fatal when the back-buffer count and frames in flight cannot form a swap chain that serves the device's client.
void RequireUsablePresentationSettings(const RhiDeviceDesc& desc) noexcept;
