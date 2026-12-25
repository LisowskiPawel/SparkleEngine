// The launch sequence every product shares, from process setup to the product's run function, including failure reporting.

#pragma once

#include "Application/Public/ApplicationAPI.h"

#include <functional>

struct RendererGraphicsLaunch;

using ApplicationRun = std::function<void(const RendererGraphicsLaunch&)>;

// Returns the process exit code. A failure is shown to the user under failureTitle.
SPARKLE_APPLICATION_API int LaunchApplication(const wchar_t* threadRole, const char* failureTitle, const ApplicationRun& run);
