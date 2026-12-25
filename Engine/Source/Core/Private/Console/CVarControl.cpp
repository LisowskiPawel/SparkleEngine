// The control path for console variables: one request lists, queries or assigns them as an all-or-nothing batch.

#include "Core/Public/Console/CVarControl.h"
#include "Core/Public/Console/CVar.h"
#include "Core/Public/Strings/StringUtils.h"

#include <string>
#include <string_view>
#include <vector>

static CVarControlValue ReadCVar(const ConsoleVariableBase& variable)
{
	return {.Name = std::string(variable.GetName()), .Value = variable.GetValueAsString(), .Type = variable.GetValueTypeName(), .Description = std::string(variable.GetDescription())};
}

static CVarControlResult ListCVars(std::string_view filter)
{
	CVarControlResult result;
	for (const ConsoleVariableBase* variable : ConsoleVariableBase::GetRegistered())
	{
		const bool bNameMatches = Strings::ContainsIgnoreCase(variable->GetName(), filter);
		if (bNameMatches || Strings::ContainsIgnoreCase(variable->GetDescription(), filter))
		{
			result.Values.push_back(ReadCVar(*variable));
		}
	}

	return result;
}

CVarControlResult ExecuteCVarControl(const CVarControlRequest& request)
{
	if (request.Operation == CVarControlOperation::List)
	{
		return ListCVars(request.Filter);
	}

	// A batch applies only after every entry is accepted.
	const bool bSet = request.Operation == CVarControlOperation::Set;
	std::vector<ConsoleVariableBase*> variables;
	variables.reserve(request.Entries.size());
	for (const CVarControlEntry& entry : request.Entries)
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

	CVarControlResult result;
	result.Values.reserve(variables.size());
	for (std::size_t index = 0; index < variables.size(); ++index)
	{
		if (bSet)
		{
			variables[index]->AssignValue(request.Entries[index].Value);
		}

		result.Values.push_back(ReadCVar(*variables[index]));
	}

	return result;
}
