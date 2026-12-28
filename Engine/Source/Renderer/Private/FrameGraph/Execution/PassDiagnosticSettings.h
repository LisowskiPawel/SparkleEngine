// GPU markers emitted during frame graph execution.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

enum class RendererDiagnosticMarkerVerbosity : std::uint8_t
{
	Off = 0,
	FramePass = 1,
	Detailed = 2,
};

extern ConsoleVariable<RendererDiagnosticMarkerVerbosity> CVarRendererDiagnosticMarkerVerbosity;
