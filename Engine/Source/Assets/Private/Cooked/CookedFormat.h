// Integrity checks every stored asset form shares.

#pragma once

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"

#include <format>
#include <limits>
#include <string_view>

namespace Assets
{
	inline void RequireMagic(Files::BinarySpanReader& reader, std::uint32_t magic, std::string_view format)
	{
		if (reader.Read<std::uint32_t>() != magic)
		{
			const std::string message = std::format("File is not a cooked {}; recook the asset.", format);
			throw Diagnostics::Error(message);
		}
	}

	inline std::uint32_t GetCount(std::size_t count, std::string_view format)
	{
		if (count > (std::numeric_limits<std::uint32_t>::max)())
		{
			const std::string message = std::format("Cooked {} holds more elements than its format can count.", format);
			throw Diagnostics::Error(message);
		}
		return static_cast<std::uint32_t>(count);
	}
}
