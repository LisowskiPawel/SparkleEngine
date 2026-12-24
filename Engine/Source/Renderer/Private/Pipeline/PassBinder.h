#pragma once

#include "RHI/Public/Bindings/RenderBindingLayout.h"

#include <cstdint>

class RenderCommandList;
class FrameGraphResourceCommands;
class PassParameterSet;

enum class ERhiBindPoint : std::uint8_t;

void BindPassParameters(RenderCommandList& commandList, const FrameGraphResourceCommands& resources, const RenderBindingLayout& layout, const PassParameterSet& parameterSet, ERhiBindPoint domain);
