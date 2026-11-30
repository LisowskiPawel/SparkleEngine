#include "PCH.h"

#include "Paths/UserStatePaths.h"

#include <memory>
#include <stdexcept>

#include <ShlObj.h>

namespace Filesystem
{
	std::filesystem::path ResolveSparkleUserStateRoot()
	{
		PWSTR knownFolderPath = nullptr;
		const HRESULT folderResult = SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &knownFolderPath);
		const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> localAppData(knownFolderPath, &CoTaskMemFree);
		if (FAILED(folderResult))
		{
			throw std::runtime_error("Cannot resolve Windows LocalAppData for Sparkle per-user state.");
		}
		return std::filesystem::path(localAppData.get()) / "SparkleEngine";
	}
}
