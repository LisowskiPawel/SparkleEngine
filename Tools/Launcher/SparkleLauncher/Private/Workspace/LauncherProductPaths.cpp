#include "Workspace/LauncherProductPaths.h"

#include "ToolOutputPaths.h"

#include <string>
#include <system_error>

namespace SparkleLauncher
{
	bool HasBuildSources(const std::filesystem::path& root)
	{
		std::error_code error;
		return std::filesystem::is_regular_file(root / "CMakeLists.txt", error) && !error;
	}

	static std::filesystem::path ResolveExecutable(const std::filesystem::path& directory, std::string_view target)
	{
		std::string fileName(target);
#ifdef _WIN32
		fileName += ".exe";
#endif
		return directory / fileName;
	}

	std::filesystem::path ResolveToolExecutable(const std::filesystem::path& root, std::string_view target, std::string_view profile)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(root);
		const auto product = outputs.ToolTargetOutputs(target, profile);
		return ResolveExecutable(product.BinaryDirectory, target);
	}

}
