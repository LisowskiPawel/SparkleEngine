// Turns the reflection of cooked shaders into the binding layout that their pipeline needs.

#pragma once

#include "RHI/Public/Bindings/RhiBindingLayout.h"

std::vector<RhiBindingLayoutItem> CompileReflectedBindings(const RhiBindingLayoutDesc& desc, std::size_t maximumLocationsPerParameter);
