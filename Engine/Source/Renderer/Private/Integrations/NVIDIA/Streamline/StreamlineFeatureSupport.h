// Answers whether a Streamline feature can run on this machine.

#pragma once

#include <sl.h>

// The adapter, its driver and the feature's runtime files decide it once, when the device is created.
bool IsStreamlineFeatureSupported(sl::Feature feature) noexcept;
