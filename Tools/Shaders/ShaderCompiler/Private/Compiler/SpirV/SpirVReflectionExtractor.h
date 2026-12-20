#pragma once

#include "Compiler/Output/ShaderReflection.h"

#include <cstdint>
#include <span>
#include <vector>

// SPIR-V -> ShaderReflection extractor backed by SPIRV-Reflect.
// SPIRV-Reflect symbols stay confined to the compiler's SPIR-V implementation.
struct ShaderDescriptorBindingRemap;

ShaderReflection NormalizeAndReflectSpirV(std::vector<std::uint8_t>& bytecode, std::span<const ShaderDescriptorBindingRemap> remaps);
