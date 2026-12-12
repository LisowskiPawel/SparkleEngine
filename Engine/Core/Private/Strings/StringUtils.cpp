#include "PCH.h"

#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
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

	static std::string_view Unquote(std::string_view str) noexcept
	{
		constexpr std::size_t quoteCharacterCount = 2;
		const bool bCanHaveQuotes = str.size() >= quoteCharacterCount;
		const bool bStartsWithQuote = bCanHaveQuotes && str.front() == '"';
		const bool bQuoted = bStartsWithQuote && str.back() == '"';
		if (bQuoted)
		{
			return str.substr(1, str.size() - quoteCharacterCount);
		}
		return str;
	}

	std::string TrimCopy(std::string_view str)
	{
		return std::string(TrimAsciiWhitespace(str));
	}

	std::string UnquoteCopy(std::string_view str)
	{
		const std::string_view trimmed = TrimAsciiWhitespace(str);
		const std::string_view unquoted = Unquote(trimmed);
		return std::string(unquoted);
	}

	std::vector<std::string_view> Split(std::string_view str, char separator, bool bKeepEmptyFields)
	{
		std::vector<std::string_view> fields;
		std::size_t start = 0;
		while (start <= str.size())
		{
			const std::size_t separatorIndex = str.find(separator, start);
			const std::size_t end = separatorIndex == std::string_view::npos ? str.size() : separatorIndex;
			const std::string_view field = str.substr(start, end - start);
			const bool bHasField = !field.empty();
			if (bKeepEmptyFields || bHasField)
			{
				fields.push_back(field);
			}

			if (separatorIndex == std::string_view::npos)
			{
				break;
			}
			start = separatorIndex + 1;
		}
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
		const std::string_view trimmed = TrimAsciiWhitespace(str);
		const bool bIsTrueTokenTrimmed = EqualsIgnoreCase(trimmed, "true") || trimmed == "1";
		const bool bIsTrueTokenIgnoreCase = bIsTrueTokenTrimmed || (EqualsIgnoreCase(trimmed, "yes"));
		const bool bIsTrueToken = bIsTrueTokenIgnoreCase || (EqualsIgnoreCase(trimmed, "on"));

		if (bIsTrueToken)
		{
			bOutValue = true;
			return true;
		}

		const bool bIsFalseTokenTrimmed = EqualsIgnoreCase(trimmed, "false") || trimmed == "0";
		const bool bIsFalseTokenIgnoreCase = bIsFalseTokenTrimmed || (EqualsIgnoreCase(trimmed, "no"));
		const bool bIsFalseToken = bIsFalseTokenIgnoreCase || (EqualsIgnoreCase(trimmed, "off"));

		if (bIsFalseToken)
		{
			bOutValue = false;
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
