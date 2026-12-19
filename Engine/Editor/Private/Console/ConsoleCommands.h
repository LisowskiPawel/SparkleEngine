#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Editor/Public/Console/ConsoleOutput.h"

#include <functional>
#include <string_view>

// The session owns these synchronous actions; UI composition binds their existing execution owners.
struct ConsoleCommandActions final
{
	const CVarControlExecutor& Variables;
	std::function<ConsoleCommandResult(bool)> CompileShaders;
	std::function<ConsoleCommandResult()> ReloadShaders;

	ConsoleCommandResult RequestShaderCompile(bool bGenerateSymbols) const;
};

ConsoleCommandResult ExecuteConsoleLine(const ConsoleCommandActions& actions, std::string_view input);
