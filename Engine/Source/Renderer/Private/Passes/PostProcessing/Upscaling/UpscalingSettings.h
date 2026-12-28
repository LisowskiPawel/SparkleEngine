// The requested quality and the upscaler available for a view.

#pragma once

#include "Renderer/Public/Passes/PostProcessing/Upscaling/UpscalerKind.h"
#include "Renderer/Public/Passes/PostProcessing/Upscaling/UpscalerQualityMode.h"
#include "Shaders/Resources/RenderViewModeConstants.hlsli"

UpscalerQualityMode GetUpscalerQualityMode() noexcept;
UpscalerKind GetUpscaler(RenderViewMode viewMode = RenderViewMode::Lit);
const char* GetUpscalerName();
