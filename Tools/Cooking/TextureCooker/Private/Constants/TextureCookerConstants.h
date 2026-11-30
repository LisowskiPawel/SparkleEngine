#pragma once

#include <string_view>

class TextureCookerConstants final
{
public:
	static constexpr int ExitSuccess = 0;
	static constexpr int ExitUsageError = 1;
	static constexpr int ExitLoadRequestFileFailed = 6;
	static constexpr int ExitCookFailed = 7;

	static constexpr std::string_view CookRequestFileCommand = "cook-request-file";
};
