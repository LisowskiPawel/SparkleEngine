// Text operations shared across modules: ASCII trimming, splitting, comparison and name=value line fields.

#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <string_view>
#include <vector>

namespace Strings
{
	static constexpr std::string_view AsciiWhitespace = " \t\r\n";

	bool IsAsciiWhitespace(char character) noexcept
	{
		const bool bAsciiWhitespace = AsciiWhitespace.find(character) != std::string_view::npos;
		return bAsciiWhitespace;
	}

	std::string_view TrimAsciiWhitespace(std::string_view str) noexcept
	{
		const std::size_t start = str.find_first_not_of(AsciiWhitespace);
		const bool bIsNpos = start == std::string_view::npos;
		if (bIsNpos)
		{
			return {};
		}

		const std::size_t end = str.find_last_not_of(AsciiWhitespace);
		const std::string_view trimAsciiWhitespace = str.substr(start, end - start + 1);
		return trimAsciiWhitespace;
	}

	std::string UnquoteCopy(std::string_view str)
	{
		str = TrimAsciiWhitespace(str);
		const bool bStartsWithQuote = str.size() >= 2 && str.front() == '"';
		const bool bQuoted = bStartsWithQuote && str.back() == '"';
		if (bQuoted)
		{
			str = str.substr(1, str.size() - 2);
		}

		auto unquoteCopy = std::string(str);
		return unquoteCopy;
	}

	std::vector<std::string_view> Split(std::string_view str, char separator)
	{
		std::vector<std::string_view> fields;
		for (std::size_t end = str.find(separator); end != std::string_view::npos; end = str.find(separator))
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
		std::ranges::transform(
			lowered,
			lowered.begin(),
			[](const unsigned char character)
			{
				auto convertedValue = static_cast<char>(std::tolower(character));
				return convertedValue;
			});
		return lowered;
	}

	static bool CharactersEqualIgnoreCase(unsigned char left, unsigned char right) noexcept
	{
		const bool bCharactersEqualIgnoreCase = std::tolower(left) == std::tolower(right);
		return bCharactersEqualIgnoreCase;
	}

	bool EqualsIgnoreCase(std::string_view lhs, std::string_view rhs) noexcept
	{
		const bool bEqualsIgnoreCase = std::ranges::equal(lhs, rhs, CharactersEqualIgnoreCase);
		return bEqualsIgnoreCase;
	}

	bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) noexcept
	{
		const auto match = std::ranges::search(haystack, needle, CharactersEqualIgnoreCase);
		const bool bContainsIgnoreCase = needle.empty() || !match.empty();
		return bContainsIgnoreCase;
	}

	bool TryParseBool(std::string_view str, bool& bOutValue)
	{
		constexpr std::array<std::string_view, 4> enabled{"true", "1", "yes", "on"};
		constexpr std::array<std::string_view, 4> disabled{"false", "0", "no", "off"};

		const std::string_view token = TrimAsciiWhitespace(str);
		const auto matches = [token](std::string_view choice)
		{
			const bool bMatches = EqualsIgnoreCase(token, choice);
			return bMatches;
		};

		const bool bEnabled = std::ranges::any_of(enabled, matches);
		const bool bAlreadyConfigured = bEnabled || std::ranges::any_of(disabled, matches);
		if (bAlreadyConfigured)
		{
			bOutValue = bEnabled;
			return true;
		}

		return false;
	}

	bool TrySplitKeyValue(std::string_view str, char separator, std::string_view& outKey, std::string_view& outValue) noexcept
	{
		const std::size_t separatorIndex = str.find(separator);
		const bool bIsNpos = separatorIndex == std::string::npos;
		if (bIsNpos)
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
		const bool bSkipLine = text.empty() || bComment;
		if (bSkipLine)
		{
			SectionedTextLine sectionedTextLine = {SectionedTextLineKind::Ignored, {}, {}};
			return sectionedTextLine;
		}

		const bool bSectionHeader = text.starts_with('[') && text.ends_with(']');
		if (bSectionHeader)
		{
			SectionedTextLine resolvedSectionedTextLine = {SectionedTextLineKind::Section, text, {}};
			return resolvedSectionedTextLine;
		}

		SectionedTextLine line{SectionedTextLineKind::Field, {}, {}};
		const bool bTrySplitKeyValue = TrySplitKeyValue(text, '=', line.Key, line.Value);
		if (!bTrySplitKeyValue)
		{
			line.Kind = SectionedTextLineKind::Malformed;
		}

		return line;
	}
}
