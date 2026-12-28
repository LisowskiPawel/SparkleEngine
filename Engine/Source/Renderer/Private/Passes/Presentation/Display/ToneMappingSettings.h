// The console variable that selects the curve high dynamic range color is mapped to the display with.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"
#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"

extern ConsoleVariable<EngineToneMapper> CVarToneMapper;
