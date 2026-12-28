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
	return {.Name = std::string(name), .Value = variable.GetValueAsString(), .Type = variable.GetValueTypeName(), .Description = std::string(description)};
}

static ConsoleVariableControlResult ListVariables(std::string_view filter)
{
	ConsoleVariableControlResult result;
	for (const ConsoleVariableBase* variable : ConsoleVariableBase::GetRegistered())
	{
		const auto name = variable->GetName();
		const bool bNameMatches = Strings::ContainsIgnoreCase(name, filter);
		const auto description = variable->GetDescription();
		if (bNameMatches || Strings::ContainsIgnoreCase(description, filter))
		{
			auto variableValue = ReadVariable(*variable);
			result.Values.push_back(std::move(variableValue));
		}
	}

	return result;
}

ConsoleVariableControlResult ExecuteConsoleVariableControl(const ConsoleVariableControlRequest& request)
{
	if (request.Operation == ConsoleVariableControlOperation::List)
	{
		return ListVariables(request.Filter);
	}

	// A batch applies only after every entry is accepted.
	const bool bSet = request.Operation == ConsoleVariableControlOperation::Set;
	std::vector<ConsoleVariableBase*> variables;
	const auto entryCount = request.Entries.size();
	variables.reserve(entryCount);
	for (const ConsoleVariableControlEntry& entry : request.Entries)
	{
		ConsoleVariableBase* variable = ConsoleVariableBase::Find(entry.Name);
		if (variable == nullptr)
		{
			return {.Error = "unknown CVar: " + entry.Name};
		}
		if (const char* error = bSet ? variable->CheckValue(entry.Value) : nullptr)
		{
			return {.Error = "failed to set " + entry.Name + ": " + error};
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
