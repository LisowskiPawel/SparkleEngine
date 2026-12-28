// The shadow settings: whether direct lights cast shadows and how shadow rays are traced.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

extern ConsoleVariable<bool> CVarDirectShadows;
extern ConsoleVariable<float> CVarRayTracedShadowMaxDistance;

bool IsDirectShadowsActive() noexcept;
