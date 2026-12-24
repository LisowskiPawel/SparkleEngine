#pragma once

#include "Compiler/Output/ShaderReflection.h"

#include <cstdint>
#include <span>

struct ShaderRegistrationDesc;

// Reads the reflection payload of a stage shader, or of the registered export in a ray-tracing library.
ShaderReflection ExtractDxilReflection(std::span<const std::uint8_t> payload, const ShaderRegistrationDesc& shader);
