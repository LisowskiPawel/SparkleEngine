// The control path for console variables: one request lists, queries or assigns them as an all-or-nothing batch.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

enum class ConsoleVariableControlOperation : std::uint8_t
{
	Query,
	Set,
	List
};

struct ConsoleVariableControlEntry final
{
	std::string Name;
	std::string Value;
};

struct ConsoleVariableControlRequest final
{
	ConsoleVariableControlOperation Operation = ConsoleVariableControlOperation::Query;
	std::vector<ConsoleVariableControlEntry> Entries;
	std::string Filter;
};

struct ConsoleVariableControlValue final
{
	std::string Name;
	std::string Value;
	std::string Type;
	std::string Description;
};

struct ConsoleVariableControlResult final
{
	std::string Error;
	std::vector<ConsoleVariableControlValue> Values;
};

// One host-bound operation, not a registry of feature callbacks. Inputs/results own their cross-thread strings.
using ConsoleVariableControlExecutor = std::function<ConsoleVariableControlResult(ConsoleVariableControlRequest)>;

SPARKLE_CORE_API ConsoleVariableControlResult ExecuteConsoleVariableControl(const ConsoleVariableControlRequest& request);
