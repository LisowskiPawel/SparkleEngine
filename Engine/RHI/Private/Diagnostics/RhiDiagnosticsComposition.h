#pragma once

#include "Diagnostics/RhiDiagnostics.h"

#include <memory>

std::unique_ptr<RenderDiagnostics> CreateRhiDiagnosticsComposition(
    std::unique_ptr<RenderObjectDiagnostics> objectDiagnostics,
    RenderMessageDiagnostics* messageDiagnostics,
    RenderMemoryDiagnostics& memoryDiagnostics);
