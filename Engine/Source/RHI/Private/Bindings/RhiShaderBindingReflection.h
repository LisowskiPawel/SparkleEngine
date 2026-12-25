#pragma once

#include "RHI/Public/Bindings/RhiBindingLayout.h"

std::vector<CompiledBinding> CompileReflectedBindings(const RhiBindingLayoutCompileDesc& desc, std::size_t maximumLocationsPerParameter);
