#include "Workspace/LauncherProductPaths.h"

#include <system_error>

namespace SparkleLauncher
{
	bool HasBuildSources(const std::filesystem::path& root)
	{
		std::error_code error;
		return std::filesystem::is_regular_file(root / "CMakeLists.txt", error) && !error;
	}

}
