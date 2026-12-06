#include "PCH.h"

#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>

#include <format>

namespace Files
{
	std::filesystem::path BuildTemporaryPath(const std::filesystem::path& path, std::string_view suffix)
	{
		std::filesystem::path temporaryPath = path;
		temporaryPath += std::string(suffix.empty() ? std::string_view{".tmp"} : suffix);
		return temporaryPath;
	}

	bool TryFinalizeTemporaryFile(const std::filesystem::path& temporaryPath, const std::filesystem::path& finalPath, std::string& outErrorMessage)
	{
		if (MoveFileExW(temporaryPath.c_str(), finalPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
		{
			outErrorMessage.clear();
			return true;
		}
		const DWORD moveError = GetLastError();
		const auto temporaryText = Strings::ToNarrow(temporaryPath.native());
		const auto finalText = Strings::ToNarrow(finalPath.native());
		outErrorMessage = std::format("Failed to move temporary file '{}' into place as '{}': {}", temporaryText, finalText, moveError);
		return false;
	}

	void CleanupTemporaryFile(const std::filesystem::path& temporaryPath) noexcept
	{
		std::error_code errorCode;
		std::filesystem::remove(temporaryPath, errorCode);
	}
}
