#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <fstream>
#include <limits>
#include <string_view>

namespace Files
{
	bool TryReadAllText(const std::filesystem::path& path, std::string& output, std::string& outErrorMessage, std::size_t maximumBytes)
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
		input.read(output.data(), static_cast<std::streamsize>(fileSize));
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
}
