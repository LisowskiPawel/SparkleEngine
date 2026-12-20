#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Strings
{
	SPARKLE_CORE_API bool IsAsciiWhitespace(char character) noexcept;
	SPARKLE_CORE_API bool IsNullTerminated(std::span<const char> buffer) noexcept;
	SPARKLE_CORE_API std::string_view TrimAsciiWhitespace(std::string_view str) noexcept;
	SPARKLE_CORE_API std::string UnquoteCopy(std::string_view str);
	SPARKLE_CORE_API std::vector<std::string_view> Split(std::string_view str, char separator);
	SPARKLE_CORE_API std::string ToLowerCopy(std::string_view str);
	SPARKLE_CORE_API bool EqualsIgnoreCase(std::string_view lhs, std::string_view rhs) noexcept;
	SPARKLE_CORE_API bool StartsWithIgnoreCase(std::string_view value, std::string_view prefix) noexcept;
	SPARKLE_CORE_API bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) noexcept;
	SPARKLE_CORE_API bool TryParseBool(std::string_view str, bool& bOutValue);

	enum class SectionedTextLineKind : std::uint8_t
	{
		Ignored,
		Section,
		Field,
		Malformed,
	};

	struct SectionedTextLine final
	{
		SectionedTextLineKind Kind;
		std::string_view Key;
		std::string_view Value;
	};

	SPARKLE_CORE_API SectionedTextLine ReadSectionedTextLine(std::string_view text) noexcept;
	SPARKLE_CORE_API bool TrySplitKeyValue(std::string_view str, char separator, std::string_view& outKey, std::string_view& outValue) noexcept;
	SPARKLE_CORE_API std::string Join(std::span<const std::string_view> values, std::string_view separator, std::size_t firstValueIndex = 0);
	SPARKLE_CORE_API std::string Join(std::span<const std::string> values, std::string_view separator, std::size_t firstValueIndex = 0);

	// UTF-8 <-> native wide text; invalid encoding throws std::invalid_argument.
	SPARKLE_CORE_API std::wstring ToWide(std::string_view str);
	SPARKLE_CORE_API std::string ToNarrow(std::wstring_view str);
}
