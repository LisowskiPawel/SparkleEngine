// Makes SPIR-V shaders agree on descriptor bindings across the catalog and translates their reflection for the cook.

#pragma once

#include "Compiler/ShaderReflection.h"

#include <cstdint>
#include <span>
#include <vector>

struct ShaderDescriptorBinding;

// Moves descriptors to their canonical bindings in place, then reflects the final code.
ShaderReflection NormalizeAndReflectSpirV(std::vector<std::uint8_t>& bytecode, std::span<const ShaderDescriptorBinding> remaps);
