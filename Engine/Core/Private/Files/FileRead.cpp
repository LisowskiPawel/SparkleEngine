#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <fstream>
#include <limits>
#include <string_view>

namespace Files
{
	template <typename Buffer> static bool TryReadFile(const std::filesystem::path& path, Buffer& output, std::string& outErrorMessage, std::size_t maximumBytes, bool bAllowEmpty)
	{
		const auto fail = [&](std::string_view reason)
		{
			outErrorMessage = std::format("{} '{}'", reason, Strings::ToNarrow(path.native()));
			return false;
		};
		std::ifstream input(path, std::ios::binary | std::ios::ate);
		if (!input)
		{
			return fail("Failed to open");
		}

		const std::ifstream::pos_type fileSize = input.tellg();
		const bool bEmpty = fileSize == 0;
		if (bEmpty && !bAllowEmpty)
		{
			return fail("Cannot read empty file");
		}
		const auto streamSizeLimit = static_cast<std::uint64_t>((std::numeric_limits<std::streamsize>::max)());
		const auto readLimit = std::min<std::uint64_t>({maximumBytes, output.max_size(), streamSizeLimit});
		const bool bSizeKnown = fileSize >= 0;
		const bool bWithinReadLimit = static_cast<std::uint64_t>(fileSize) <= readLimit;
		if (!bSizeKnown || !bWithinReadLimit)
		{
			return fail("File size unavailable or exceeds read limit for");
		}

		output.resize(static_cast<std::size_t>(fileSize));
		input.seekg(0, std::ios::beg);
		input.read(reinterpret_cast<char*>(output.data()), static_cast<std::streamsize>(fileSize));
		const bool bReadComplete = static_cast<bool>(input);
		const bool bAtEnd = bReadComplete && input.peek() == std::ifstream::traits_type::eof();
		const bool bReadFailed = input.bad();
		if (!bAtEnd || bReadFailed)
		{
			output.clear();
			return fail("Failed to read");
		}

		outErrorMessage.clear();
		return true;
	}

	bool TryReadAllBytes(const std::filesystem::path& path, std::vector<std::uint8_t>& outBytes, std::string& outErrorMessage, std::size_t maximumBytes)
	{
		return TryReadFile(path, outBytes, outErrorMessage, maximumBytes, false);
	}

	bool TryReadAllText(const std::filesystem::path& path, std::string& outText, std::string& outErrorMessage, std::size_t maximumBytes)
	{
		return TryReadFile(path, outText, outErrorMessage, maximumBytes, true);
	}
}
