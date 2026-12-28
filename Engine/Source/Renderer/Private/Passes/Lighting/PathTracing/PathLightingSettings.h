// The settings of the light paths, shared by every pass that traces them.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

extern ConsoleVariable<bool> CVarIndirectDiffuse;
extern ConsoleVariable<bool> CVarIndirectSpecular;
extern ConsoleVariable<bool> CVarIndirectShadows;
extern ConsoleVariable<std::uint32_t> CVarPathBounceCount;

bool IsIndirectLightingEnabled() noexcept;
std::uint64_t AppendPathLightingHistoryInvalidationHash(std::uint64_t hash) noexcept;
