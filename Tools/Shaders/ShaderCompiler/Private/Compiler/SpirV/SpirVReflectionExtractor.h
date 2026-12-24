#pragma once

#include "Compiler/Output/ShaderReflection.h"

#include <cstdint>
#include <span>
#include <vector>

struct ShaderDescriptorBinding;

// Moves descriptors to their canonical bindings in place, then reflects the final code.
ShaderReflection NormalizeAndReflectSpirV(std::vector<std::uint8_t>& bytecode, std::span<const ShaderDescriptorBinding> remaps);
