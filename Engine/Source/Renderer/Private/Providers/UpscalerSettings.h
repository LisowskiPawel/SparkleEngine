// The upscaler settings: which provider resolves the image and at what quality.

#pragma once

#include "Core/Public/Console/CVar.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"

extern ConsoleVariable<UpscalerProviderKind> CVarUpscalerProvider;
extern ConsoleVariable<UpscalerQualityMode> CVarUpscalerQualityMode;
