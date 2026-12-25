// The host's external GPU capture operations as the editor viewport toolbar calls them.

#pragma once

#include "RHI/Public/Diagnostics/RhiExternalCapture.h"

#include <cstdint>
#include <functional>

struct EditorExternalCaptureCommands final
{
	std::function<ExternalCaptureSnapshot()> Observe;
	std::function<void(std::uint64_t)> Request;
};
