#pragma once

#include "Core/Public/Console/CVar.h"
#include "Renderer/Public/Settings/EngineRenderingRayReconstructionTypes.h"
#include "Assets/Shaders/Resources/RenderViewModeConstants.hlsli"

extern ConsoleVariable<EngineRayReconstructionMode> CVarRayReconstructionMode;

bool IsRayReconstructionEnabled() noexcept;
bool ShouldUseRayReconstruction(RenderViewMode viewMode) noexcept;
const char* RayReconstructionModeToString(EngineRayReconstructionMode mode) noexcept;
