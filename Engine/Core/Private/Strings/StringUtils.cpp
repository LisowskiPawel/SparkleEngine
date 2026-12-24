#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <spdlog/fmt/ranges.h>

namespace Strings
{
	static constexpr std::string_view AsciiWhitespace = " \t\r\n";

	bool IsAsciiWhitespace(char character) noexcept
	{
		return AsciiWhitespace.find(character) != std::string_view::npos;
	}

	bool IsNullTerminated(std::span<const char> buffer) noexcept
	{
		return std::ranges::any_of(buffer, [](const char character) { return character == '\0'; });
	}

	std::string_view TrimAsciiWhitespace(std::string_view str) noexcept
	{
		const std::size_t start = str.find_first_not_of(AsciiWhitespace);
		if (start == std::string_view::npos)
		{
			return {};
		}
		const std::size_t end = str.find_last_not_of(AsciiWhitespace);
		return str.substr(start, end - start + 1);
	}

	std::string UnquoteCopy(std::string_view str)
	{
		str = TrimAsciiWhitespace(str);
		const bool bStartsWithQuote = str.size() >= 2 && str.front() == '"';
		if (bStartsWithQuote && str.back() == '"')
		{
			str = str.substr(1, str.size() - 2);
		}
		return std::string(str);
	}

	std::vector<std::string_view> Split(std::string_view str, char separator)
	{
		std::vector<std::string_view> fields;
		for (auto end = str.find(separator); end != std::string_view::npos; end = str.find(separator))
		{
			fields.push_back(str.substr(0, end));
			str.remove_prefix(end + 1);
		}
		fields.push_back(str);
		return fields;
	}

	std::string ToLowerCopy(std::string_view str)
	{
		std::string lowered(str);
		std::ranges::transform(lowered, lowered.begin(), [](const unsigned char character) { return static_cast<char>(std::tolower(character)); });
		return lowered;
	}

	static bool CharactersEqualIgnoreCase(unsigned char left, unsigned char right) noexcept
	{
		return std::tolower(left) == std::tolower(right);
	}

	bool EqualsIgnoreCase(std::string_view lhs, std::string_view rhs) noexcept
	{
		return std::ranges::equal(lhs, rhs, CharactersEqualIgnoreCase);
	}

	bool StartsWithIgnoreCase(std::string_view value, std::string_view prefix) noexcept
	{
		return EqualsIgnoreCase(value.substr(0, prefix.size()), prefix);
	}

	bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) noexcept
	{
		const auto match = std::ranges::search(haystack, needle, CharactersEqualIgnoreCase);
		return needle.empty() || !match.empty();
	}

	bool TryParseBool(std::string_view str, bool& bOutValue)
	{
		constexpr std::array<std::string_view, 4> enabled{"true", "1", "yes", "on"};
		constexpr std::array<std::string_view, 4> disabled{"false", "0", "no", "off"};
		const auto token = TrimAsciiWhitespace(str);
		const auto matches = [token](std::string_view choice)
		{
			return EqualsIgnoreCase(token, choice);
		};
		const bool bEnabled = std::ranges::any_of(enabled, matches);
		if (bEnabled || std::ranges::any_of(disabled, matches))
		{
			bOutValue = bEnabled;
			return true;
		}
		return false;
	}

	bool TrySplitKeyValue(std::string_view str, char separator, std::string_view& outKey, std::string_view& outValue) noexcept
	{
		const std::size_t separatorIndex = str.find(separator);
		if (separatorIndex == std::string::npos)
		{
			return false;
		}

		outKey = TrimAsciiWhitespace(str.substr(0, separatorIndex));
		outValue = TrimAsciiWhitespace(str.substr(separatorIndex + 1));
		return true;
	}

	SectionedTextLine ReadSectionedTextLine(std::string_view text) noexcept
	{
		text = TrimAsciiWhitespace(text);
		const bool bComment = text.starts_with('#') || text.starts_with(';');
		if (text.empty() || bComment)
		{
			return {SectionedTextLineKind::Ignored, {}, {}};
		}
		if (text.starts_with('[') && text.ends_with(']'))
		{
			return {SectionedTextLineKind::Section, text, {}};
		}

		SectionedTextLine line{SectionedTextLineKind::Field, {}, {}};
		if (!TrySplitKeyValue(text, '=', line.Key, line.Value))
		{
			line.Kind = SectionedTextLineKind::Malformed;
		}
		return line;
	}

	std::string Join(std::span<const std::string_view> values, std::string_view separator, std::size_t firstValueIndex)
	{
		return fmt::format("{}", fmt::join(values.subspan(std::min(firstValueIndex, values.size())), separator));
	}

	std::string Join(std::span<const std::string> values, std::string_view separator, std::size_t firstValueIndex)
	{
		return fmt::format("{}", fmt::join(values.subspan(std::min(firstValueIndex, values.size())), separator));
	}
}
