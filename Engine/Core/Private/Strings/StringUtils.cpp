#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Strings
{
	bool IsAsciiWhitespace(char character) noexcept
	{
		return character == ' ' || character == '\t' || character == '\r' || character == '\n';
	}

	bool IsNullTerminated(std::span<const char> buffer) noexcept
	{
		return std::ranges::any_of(buffer, [](const char character) { return character == '\0'; });
	}

	std::string_view TrimAsciiWhitespace(std::string_view str) noexcept
	{
		constexpr std::string_view whitespace = " \t\r\n";
		const std::size_t start = str.find_first_not_of(whitespace);
		if (start == std::string_view::npos)
		{
			return {};
		}
		const std::size_t end = str.find_last_not_of(whitespace);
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
		if (prefix.size() > value.size())
		{
			return false;
		}

		const std::string_view valuePrefix = value.substr(0, prefix.size());
		return EqualsIgnoreCase(valuePrefix, prefix);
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

	template <typename TText> static std::string JoinStrings(std::span<const TText> values, std::string_view separator, std::size_t firstValueIndex)
	{
		std::string output;
		for (std::size_t index = firstValueIndex; index < values.size(); ++index)
		{
			if (index > firstValueIndex)
			{
				output += separator;
			}
			output += values[index];
		}
		return output;
	}

	std::string Join(std::span<const std::string_view> values, std::string_view separator, std::size_t firstValueIndex)
	{
		return JoinStrings(values, separator, firstValueIndex);
	}

	std::string Join(std::span<const std::string> values, std::string_view separator, std::size_t firstValueIndex)
	{
		return JoinStrings(values, separator, firstValueIndex);
	}
}
