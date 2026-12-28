// The surface lobes evaluated under direct light.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

extern ConsoleVariable<bool> CVarDirectDiffuse;
extern ConsoleVariable<bool> CVarDirectSpecular;
extern ConsoleVariable<bool> CVarDirectSubsurface;

bool IsDirectLightingEnabled() noexcept;
std::uint64_t AppendDirectLightingHistoryInvalidationHash(std::uint64_t hash) noexcept;
