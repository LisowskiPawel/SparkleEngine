#pragma once

#include "RHI/Public/Diagnostics/RhiExternalCapture.h"

#include <functional>

struct EditorExternalCaptureCommands final
{
	std::function<ExternalCaptureSnapshot()> Observe;
	std::function<void()> Request;
};
