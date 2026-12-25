// The console command line: the host actions a command may invoke and the execution of one input line.

#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Editor/Public/Console/ConsoleOutput.h"

#include <functional>
#include <string_view>

struct ConsoleCommandActions final
{
	// The executor outlives the actions.
	const CVarControlExecutor& Variables;
	std::function<ConsoleOutputRecord(bool)> CompileShaders;
	std::function<ConsoleOutputRecord()> ReloadShaders;

	ConsoleOutputRecord RequestShaderCompile(bool bGenerateSymbols) const;
};

ConsoleOutputRecord ExecuteConsoleLine(const ConsoleCommandActions& actions, std::string_view line);
