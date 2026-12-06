#pragma once

#include "Core/Public/Process/ChildProcess.h"

#include <filesystem>
#include <string_view>

namespace SparkleLauncher
{
	void AppendProcessOutputCallback(Process::ChildProcessRequest& request, Process::ChildProcessOutputCallback callback);
	std::filesystem::path ReadProcessOutputPath(std::string_view output, std::string_view prefix);
}
