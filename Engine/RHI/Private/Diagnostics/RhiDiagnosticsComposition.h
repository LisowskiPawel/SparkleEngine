#pragma once

#include "Diagnostics/RhiDiagnostics.h"

#include <memory>

std::unique_ptr<RenderDiagnostics> CreateRhiDiagnosticsComposition(
	std::unique_ptr<RenderObjectDiagnostics> objectDiagnostics,
	std::unique_ptr<RenderTimingDiagnostics> timingDiagnostics,
	RenderMessageDiagnostics* messageDiagnostics,
	RenderMemoryDiagnostics& memoryDiagnostics);
