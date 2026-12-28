// Which view modes carry HDR scene color: those are tone mapped and may be resolved by the configured upscaler.

#pragma once

#include "Shaders/Resources/RenderViewModeConstants.hlsli"

bool IsSceneColorHdr(RenderViewMode viewMode);
