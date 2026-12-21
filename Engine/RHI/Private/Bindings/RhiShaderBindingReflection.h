#pragma once

#include "Bindings/RenderBindingLayout.h"

std::vector<CompiledBinding> CompileReflectedBindings(const RenderBindingLayoutCompileDesc& desc, std::size_t maximumLocationsPerParameter);
