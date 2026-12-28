// The upscaler settings: which upscaler is asked for and at what quality.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"

extern ConsoleVariable<UpscalerKind> CVarUpscaler;
extern ConsoleVariable<UpscalerQualityMode> CVarUpscalerQualityMode;
