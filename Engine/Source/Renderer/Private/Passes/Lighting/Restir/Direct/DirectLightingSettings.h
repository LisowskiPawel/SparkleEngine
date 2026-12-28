// The direct lighting settings: which lobes of a surface direct light is evaluated for and how ReSTIR reuses its light samples.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

extern ConsoleVariable<bool> CVarDirectDiffuse;
extern ConsoleVariable<bool> CVarDirectSpecular;
extern ConsoleVariable<bool> CVarDirectSubsurface;
extern ConsoleVariable<bool> CVarRestirDirectTemporalReuse;
extern ConsoleVariable<bool> CVarRestirDirectSpatialReuse;

bool IsDirectLightingEnabled() noexcept;
std::uint64_t AppendDirectLightingHistoryInvalidationHash(std::uint64_t hash) noexcept;
