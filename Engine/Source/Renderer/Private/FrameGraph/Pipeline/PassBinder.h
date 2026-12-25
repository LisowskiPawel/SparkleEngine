#pragma once

#include "RHI/Public/Bindings/RhiBindingLayout.h"

#include <cstdint>

class RhiCommandList;
class FrameGraphPassResources;
class PassParameterSet;

enum class RhiBindPoint : std::uint8_t;

void BindPassParameters(RhiCommandList& commandList, const FrameGraphPassResources& resources, const RhiBindingLayout& layout, const PassParameterSet& parameterSet, RhiBindPoint domain);
