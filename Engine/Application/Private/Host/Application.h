#pragma once

#include "ApplicationAPI.h"

#include <functional>

struct RendererGraphicsLaunch;

namespace Application
{
	SPARKLE_APPLICATION_API int Launch(const wchar_t* role, const char* failureTitle, const std::function<void(RendererGraphicsLaunch)>& run);
}
