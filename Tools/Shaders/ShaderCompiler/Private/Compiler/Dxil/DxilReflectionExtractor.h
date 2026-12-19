#pragma once

#include "Compiler/Output/ShaderReflection.h"

#include <string_view>
#include <span>
#include <cstdint>

struct IDxcUtils;

// Reads the compiler's reflection payload independently of how compilation ran.
ShaderReflection ExtractDxilReflection(IDxcUtils& utils, std::span<const std::uint8_t> reflectionBytes);
ShaderReflection ExtractDxilLibraryReflection(IDxcUtils& utils, std::span<const std::uint8_t> reflectionBytes, std::string_view entryPoint);
