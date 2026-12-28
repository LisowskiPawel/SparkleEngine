// The control path for console variables: one request lists, queries or assigns them as an all-or-nothing batch.

#include "Core/Public/Console/ConsoleVariableControl.h"
#include "Core/Public/Console/ConsoleVariable.h"
#include "Core/Public/Strings/StringUtils.h"

#include <string>
#include <string_view>
#include <vector>

static ConsoleVariableControlValue ReadVariable(const ConsoleVariableBase& variable)
{
	const auto name = variable.GetName();
	const auto description = variable.GetDescription();
	ConsoleVariableControlValue resolvedVariable = {.Name = std::string(name), .Value = variable.GetValueAsString(), .Type = variable.GetValueTypeName(), .Description = std::string(description)};
	return resolvedVariable;
}

static ConsoleVariableControlResult ListVariables(std::string_view filter)
{
	ConsoleVariableControlResult result;
	for (const ConsoleVariableBase* variable : ConsoleVariableBase::GetRegistered())
	{
		const auto name = variable->GetName();
		const bool bNameMatches = Strings::ContainsIgnoreCase(name, filter);
		const auto description = variable->GetDescription();
		const bool bMatchesFilter = bNameMatches || Strings::ContainsIgnoreCase(description, filter);
		if (bMatchesFilter)
		{
			auto variableValue = ReadVariable(*variable);
			result.Values.push_back(std::move(variableValue));
		}
	}

	return result;
}

ConsoleVariableControlResult ExecuteConsoleVariableControl(const ConsoleVariableControlRequest& request)
{
	const bool bIsList = request.Operation == ConsoleVariableControlOperation::List;
	if (bIsList)
	{
		auto computedResolvedExecuteConsoleVariableControl = ListVariables(request.Filter);
		return computedResolvedExecuteConsoleVariableControl;
	}

	// A batch applies only after every entry is accepted.
	const bool bSet = request.Operation == ConsoleVariableControlOperation::Set;
	std::vector<ConsoleVariableBase*> variables;
	const auto entryCount = request.Entries.size();
	variables.reserve(entryCount);
	for (const ConsoleVariableControlEntry& entry : request.Entries)
	{
		ConsoleVariableBase* variable = ConsoleVariableBase::Find(entry.Name);
		const bool bMissingVariable = variable == nullptr;
		if (bMissingVariable)
		{
			ConsoleVariableControlResult executeConsoleVariableControl = {.Error = "unknown CVar: " + entry.Name};
			return executeConsoleVariableControl;
		}

		{
			const char* error = bSet ? variable->CheckValue(entry.Value) : nullptr;
			const bool bHasError = static_cast<bool>(error);
			if (bHasError)
			{
				ConsoleVariableControlResult resolvedExecuteConsoleVariableControl = {.Error = "failed to set " + entry.Name + ": " + error};
				return resolvedExecuteConsoleVariableControl;
			}
		}

		variables.push_back(variable);
	}

	ConsoleVariableControlResult result;
	const auto variableCount = variables.size();
	result.Values.reserve(variableCount);
	for (std::size_t index = 0; index < variables.size(); ++index)
	{
		if (bSet)
		{
			variables[index]->AssignValue(request.Entries[index].Value);
		}

		auto variableValue = ReadVariable(*variables[index]);
		result.Values.push_back(std::move(variableValue));
	}

	return result;
}
