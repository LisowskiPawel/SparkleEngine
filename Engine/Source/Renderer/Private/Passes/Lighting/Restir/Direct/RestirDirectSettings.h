// Temporal and spatial reuse of ReSTIR direct light samples.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

extern ConsoleVariable<bool> CVarRestirDirectTemporalReuse;
extern ConsoleVariable<bool> CVarRestirDirectSpatialReuse;

std::uint64_t AppendRestirDirectHistoryInvalidationHash(std::uint64_t hash) noexcept;
