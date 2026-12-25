// Integrity checks every stored asset form shares.

#pragma once

#include "Core/Public/Files/BinarySpanReader.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace Assets
{
	void RequireMagic(Files::BinarySpanReader& reader, std::uint32_t magic, std::string_view format);
	std::uint32_t GetCount(std::size_t count, std::string_view format);
}
