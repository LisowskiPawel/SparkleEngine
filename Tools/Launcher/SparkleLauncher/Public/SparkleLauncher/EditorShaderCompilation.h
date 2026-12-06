#pragma once

#include "Core/Public/Console/ConsoleOutput.h"

#include <filesystem>
#include <functional>
#include <stop_token>

namespace SparkleLauncher
{
	std::function<ConsoleCommandResult(bool, std::stop_token)> BindEditorShaderCompilation(std::filesystem::path workspaceRoot);
}
