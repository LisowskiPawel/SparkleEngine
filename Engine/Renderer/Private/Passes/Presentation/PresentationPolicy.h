#pragma once

#include "Renderer/Public/Viewport/RenderViewMode.h"

#include <cstdint>

enum class SceneUpscalingMethod : std::uint8_t
{
	ConfiguredProvider,
	Linear,
};

bool IsSceneColorHdr(RenderViewMode viewMode);
SceneUpscalingMethod ResolveSceneUpscalingMethod(RenderViewMode viewMode);
