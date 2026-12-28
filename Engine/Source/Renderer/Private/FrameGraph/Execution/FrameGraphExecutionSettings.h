// Console variables that control how frame-graph passes are recorded and annotated for GPU debuggers.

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
extern ConsoleVariable<bool> CVarRendererParallelFrameGraphRecording;
