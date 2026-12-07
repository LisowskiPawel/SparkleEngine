#pragma once

#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "Core/Public/Process/ChildProcess.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace SparkleLauncher
{
	inline constexpr std::string_view kWorkspaceCMakeGenerator = "Ninja Multi-Config";

	Process::ChildProcessRequest MakeCMakeConfigureRequest(const std::filesystem::path& workspaceRoot, const BuildToolchainStatus& toolchain, std::string_view operationId);

	Process::ChildProcessRequest MakeCMakeBuildRequest(
	    const std::filesystem::path& workspaceRoot,
	    const BuildToolchainStatus& toolchain,
	    std::string_view operationId,
	    std::string_view profileName,
	    const std::vector<std::string>& targets,
	    std::string_view logFileName);

}
