// Translates what the D3D12 backend reports about a compiled shader into the cook's backend-neutral reflection.

#pragma once

#include "Compiler/ShaderReflection.h"

#include <cstdint>
#include <span>

struct ShaderRegistrationDesc;

// Reads the reflection payload of a stage shader, or of the registered export in a ray-tracing library.
ShaderReflection ExtractDxilReflection(std::span<const std::uint8_t> payload, const ShaderRegistrationDesc& shader);
