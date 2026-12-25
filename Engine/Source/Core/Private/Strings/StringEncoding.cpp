// Text conversion between UTF-8 and the platform's wide encoding.

#include "PCH.h"

#include "Core/Public/Strings/StringUtils.h"

#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace Strings
{
	std::wstring ToWide(std::string_view str)
	{
		if (str.empty())
		{
			return {};
		}
		if (str.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
		{
			throw std::length_error("UTF-8 text is too long.");
		}

		const int size = static_cast<int>(str.size());
		const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, str.data(), size, nullptr, 0);
		if (length == 0)
		{
			throw std::invalid_argument("Invalid UTF-8 text.");
		}

		std::wstring result(static_cast<std::size_t>(length), L'\0');
		MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, str.data(), size, result.data(), length);
		return result;
	}

	std::string ToNarrow(std::wstring_view str)
	{
		if (str.empty())
		{
			return {};
		}
		if (str.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
		{
			throw std::length_error("Wide text is too long.");
		}

		const int size = static_cast<int>(str.size());
		const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, str.data(), size, nullptr, 0, nullptr, nullptr);
		if (length == 0)
		{
			throw std::invalid_argument("Invalid wide text.");
		}

		std::string result(static_cast<std::size_t>(length), '\0');
		WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, str.data(), size, result.data(), length, nullptr, nullptr);
		return result;
	}
}
