#pragma once

#include "RHI/Public/Bindings/RhiBindingLayout.h"

#include <cstdint>

class RhiCommandList;
class FrameGraphResourceCommands;
class PassParameterSet;

enum class ERhiBindPoint : std::uint8_t;

void BindPassParameters(RhiCommandList& commandList, const FrameGraphResourceCommands& resources, const RhiBindingLayout& layout, const PassParameterSet& parameterSet, ERhiBindPoint domain);
