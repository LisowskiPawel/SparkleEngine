// Answers whether a Streamline feature can run on this machine.

#pragma once

#include <sl.h>

struct RhiCapabilities;
struct RhiNativeDeviceQueueInterop;

bool IsStreamlineFeatureSupported(sl::Feature feature, const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop) noexcept;
