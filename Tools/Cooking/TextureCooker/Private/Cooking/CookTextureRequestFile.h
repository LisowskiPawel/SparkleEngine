#pragma once

#include <filesystem>

enum class TextureCookResult
{
	Success = 0,
	RequestReadFailed = 6,
	CookFailed = 7
};

TextureCookResult CookTextureRequestFile(const std::filesystem::path& requestFilePath);
