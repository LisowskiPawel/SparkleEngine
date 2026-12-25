// The ray-reconstruction setting and the rule for when a view uses it.

#pragma once

#include "Core/Public/Console/CVar.h"
#include "Renderer/Public/Settings/EngineRenderingRayReconstructionTypes.h"
#include "Shaders/Resources/RenderViewModeConstants.hlsli"

extern ConsoleVariable<EngineRayReconstructionMode> CVarRayReconstructionMode;

bool ShouldUseRayReconstruction(RenderViewMode viewMode) noexcept;
