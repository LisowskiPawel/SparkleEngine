// Produces human-readable SPIR-V for the shader debug export.

#pragma once

#include <cstdint>
#include <span>
#include <string>

std::string DisassembleSpirV(std::span<const std::uint8_t> bytecode);
