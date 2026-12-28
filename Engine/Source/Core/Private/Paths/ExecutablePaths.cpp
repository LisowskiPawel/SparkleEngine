// Locates the running executable on disk.

#include "PCH.h"

#include "Core/Public/Paths/ExecutablePaths.h"

namespace Filesystem
{
	std::filesystem::path GetExecutablePath()
	{
		constexpr DWORD maximumPathCharacters = 32'768;
		std::wstring path(maximumPathCharacters, L'\0');
		auto* const pathData = path.data();
		const auto pathLength = GetModuleFileNameW(nullptr, pathData, maximumPathCharacters);
		path.resize(pathLength);
		return path;
	}

	std::filesystem::path GetExecutableDirectory()
	{
		auto executableDirectory = GetExecutablePath().parent_path();
		return executableDirectory;
	}
}
