// Checks that references inside a cooked shader file stay within it.

#pragma once

#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"

#include <cstdint>
#include <span>

namespace ShaderMapRanges
{
	bool ContainsRange(std::size_t size, std::uint32_t offset, std::uint32_t count) noexcept;
	bool ContainsString(std::span<const std::uint8_t> table, ShaderMapStringRef ref) noexcept;
	bool ContainsCode(std::span<const std::uint8_t> blob, ShaderCodeBlobRef ref) noexcept;
}
