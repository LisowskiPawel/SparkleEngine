#pragma once

#include "RHI/Public/Bindings/RhiBindingLayout.h"

std::vector<RhiBindingLayoutItem> CompileReflectedBindings(const RhiBindingLayoutDesc& desc, std::size_t maximumLocationsPerParameter);
