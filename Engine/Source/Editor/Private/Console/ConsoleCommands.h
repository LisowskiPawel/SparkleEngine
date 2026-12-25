// The editor console's command language: which commands exist and what each asks of the host.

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
