// Console variables that switch each kind of light and the sky on or off.

#pragma once

#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"

bool IsLightRenderingEnabled(SceneLightKind kind) noexcept;
bool IsSkyRenderingEnabled() noexcept;
