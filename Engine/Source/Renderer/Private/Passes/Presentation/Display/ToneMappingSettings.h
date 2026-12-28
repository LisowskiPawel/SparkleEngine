// The console variable that selects the curve high dynamic range color is mapped to the display with.

#pragma once

#include "Renderer/Public/Passes/Presentation/Display/ToneMapper.h"

EngineToneMapper GetToneMapper() noexcept;
