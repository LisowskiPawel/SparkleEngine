#pragma once

#include "Shaders/Resources/RenderViewModeConstants.hlsli"

#include <cstdint>

enum class SceneUpscalingMethod : std::uint8_t
{
	ConfiguredProvider,
	Linear,
};

bool IsSceneColorHdr(RenderViewMode viewMode);
SceneUpscalingMethod ResolveSceneUpscalingMethod(RenderViewMode viewMode);
