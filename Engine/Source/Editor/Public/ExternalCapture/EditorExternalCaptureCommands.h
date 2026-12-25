// What the editor asks of its host to observe and start GPU captures in an external tool.

#pragma once

#include "RHI/Public/Diagnostics/RhiExternalCapture.h"

#include <cstdint>
#include <functional>

struct EditorExternalCaptureCommands final
{
	std::function<ExternalCaptureSnapshot()> Observe;
	std::function<void(std::uint64_t)> Request;
};
