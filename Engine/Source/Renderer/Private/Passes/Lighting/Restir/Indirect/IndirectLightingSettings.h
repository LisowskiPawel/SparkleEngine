// The indirect lighting settings: whether there is any, and which light paths ReSTIR reuses.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

extern ConsoleVariable<bool> CVarRestirIndirectTemporalReuse;
extern ConsoleVariable<bool> CVarRestirIndirectSpatialReuse;

bool IsIndirectLightingEnabled() noexcept;
std::uint64_t AppendIndirectLightingHistoryInvalidationHash(std::uint64_t hash) noexcept;
