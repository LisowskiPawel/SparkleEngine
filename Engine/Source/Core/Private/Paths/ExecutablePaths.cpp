// Resolves the running executable's path and directory.

#include "PCH.h"

#include "Core/Public/Paths/ExecutablePaths.h"

namespace Filesystem
{
	std::filesystem::path GetExecutablePath()
	{
		constexpr DWORD maximumPathCharacters = 32'768;
		std::wstring path(maximumPathCharacters, L'\0');
		path.resize(GetModuleFileNameW(nullptr, path.data(), maximumPathCharacters));
		return path;
	}

	std::filesystem::path GetExecutableDirectory()
	{
		return GetExecutablePath().parent_path();
	}
}
