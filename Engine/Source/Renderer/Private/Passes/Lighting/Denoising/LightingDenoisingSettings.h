// The lighting denoiser the device can run.

#pragma once

#include "Renderer/Public/Passes/Lighting/Denoising/LightingDenoiserKind.h"
#include "Shaders/Resources/RenderViewModeConstants.hlsli"

LightingDenoiserKind GetLightingDenoiser(RenderViewMode viewMode = RenderViewMode::Lit) noexcept;
const char* GetLightingDenoiserName() noexcept;
