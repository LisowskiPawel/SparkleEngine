// The entry sequence every Sparkle product shares: process setup, saved user settings, graphics selection, then the product's run function.

#pragma once

#include "Application/Public/ApplicationAPI.h"

#include <functional>

struct RendererGraphicsLaunch;

using ApplicationRun = std::function<void(const RendererGraphicsLaunch&)>;

// Returns the process exit code. A failure is shown to the user under failureTitle.
SPARKLE_APPLICATION_API int LaunchApplication(const wchar_t* threadRole, const char* failureTitle, const ApplicationRun& run);
