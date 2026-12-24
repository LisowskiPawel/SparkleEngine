#pragma once

#include <cstdint>
#include <filesystem>

enum class TextureCookResult : std::uint8_t
{
	Success = 0,
	RequestReadFailed = 6,
	CookFailed = 7
};

TextureCookResult CookTextureRequestFile(const std::filesystem::path& requestFilePath, const std::filesystem::path& preparedDirectory);
