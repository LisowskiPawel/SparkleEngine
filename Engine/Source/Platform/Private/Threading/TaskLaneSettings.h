// Worker counts and serial execution for the task lanes.

#pragma once

#include "Core/Public/Console/ConsoleVariable.h"

#include <cstdint>

extern ConsoleVariable<std::uint32_t> CVarTaskFrameCriticalWorkerCount;
extern ConsoleVariable<std::uint32_t> CVarTaskBackgroundWorkerCount;
extern ConsoleVariable<std::uint32_t> CVarTaskBlockingIoWorkerCount;
extern ConsoleVariable<bool> CVarTaskSerialExecution;
