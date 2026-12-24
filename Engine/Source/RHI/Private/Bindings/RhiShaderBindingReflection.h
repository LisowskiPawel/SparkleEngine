#pragma once

#include "RHI/Public/Bindings/RenderBindingLayout.h"

std::vector<CompiledBinding> CompileReflectedBindings(const RenderBindingLayoutCompileDesc& desc, std::size_t maximumLocationsPerParameter);
