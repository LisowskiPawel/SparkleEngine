// Temporal and spatial reuse of ReSTIR indirect paths.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

extern ConsoleVariable<bool> CVarRestirIndirectTemporalReuse;
extern ConsoleVariable<bool> CVarRestirIndirectSpatialReuse;

std::uint64_t AppendRestirIndirectHistoryInvalidationHash(std::uint64_t hash) noexcept;
