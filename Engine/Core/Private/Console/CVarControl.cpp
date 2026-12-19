#include "Console/CVarControl.h"
#include "Console/CVar.h"
#include "Console/CVarRegistry.h"
#include "Strings/StringUtils.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

static CVarControlValue ReadCVar(const ConsoleVariableBase& variable)
{
	return {.Name = std::string(variable.GetName()), .Value = variable.GetValueAsString(), .Type = variable.GetValueTypeName(), .Description = std::string(variable.GetDescription())};
}

static CVarControlResult ListCVars(ConsoleVariableRegistry& registry, const CVarControlRequest& request)
{
	if (!request.Entries.empty())
	{
		return {.Error = "List does not accept entries."};
	}
	CVarControlResult result;
	for (const ConsoleVariableBase* variable : registry.GetVariables())
	{
		const bool bNameMatches = Strings::ContainsIgnoreCase(variable->GetName(), request.Filter);
		if (bNameMatches || Strings::ContainsIgnoreCase(variable->GetDescription(), request.Filter))
		{
			result.Values.push_back(ReadCVar(*variable));
		}
	}
	return result;
}

static std::string PrepareCVarBatch(
    ConsoleVariableRegistry& registry,
    const CVarControlRequest& request,
    std::vector<const ConsoleVariableBase*>& variables,
    std::vector<std::function<void()>>& writes)
{
	for (const auto& entry : request.Entries)
	{
		auto* variable = registry.Find(entry.Name);
		if (variable == nullptr)
		{
			return "unknown CVar: " + entry.Name;
		}
		if (std::ranges::find(variables, variable) != variables.end())
		{
			return "duplicate CVar: " + entry.Name;
		}
		if (request.Operation == CVarControlOperation::Set)
		{
			std::string error;
			auto write = variable->PrepareWrite(entry.Value, error);
			if (!write)
			{
				return "failed to set " + entry.Name + ": " + error;
			}
			writes.push_back(std::move(write));
		}
		else if (!entry.Value.empty())
		{
			return "Query does not accept values.";
		}
		variables.push_back(variable);
	}
	return {};
}

CVarControlResult ExecuteCVarControl(ConsoleVariableRegistry& registry, CVarControlRequest request)
{
	if (request.Operation == CVarControlOperation::List)
	{
		return ListCVars(registry, request);
	}
	const bool bQuery = request.Operation == CVarControlOperation::Query;
	const bool bSet = request.Operation == CVarControlOperation::Set;
	if (!bQuery && !bSet)
	{
		return {.Error = "Invalid CVar operation."};
	}
	const bool bValidBatchSize = !request.Entries.empty() && request.Entries.size() <= 64;
	if (!bValidBatchSize || !request.Filter.empty())
	{
		return {.Error = "Query/Set requires 1 through 64 entries and no filter."};
	}

	std::vector<const ConsoleVariableBase*> variables;
	std::vector<std::function<void()>> writes;
	if (auto failure = PrepareCVarBatch(registry, request, variables, writes); !failure.empty())
	{
		return {.Error = std::move(failure)};
	}

	for (const auto& write : writes)
	{
		write();
	}
	CVarControlResult result;
	result.Values.reserve(variables.size());
	for (const auto* variable : variables)
	{
		result.Values.push_back(ReadCVar(*variable));
	}
	return result;
}
