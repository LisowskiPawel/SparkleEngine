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

struct PreparedCVar final
{
	const ConsoleVariableBase* Variable;
	std::function<void()> Write;
};

CVarControlResult ExecuteCVarControl(ConsoleVariableRegistry& registry, CVarControlRequest request)
{
	if (request.Operation == CVarControlOperation::List)
	{
		return ListCVars(registry, request);
	}
	const bool bSet = request.Operation == CVarControlOperation::Set;
	if (!bSet && request.Operation != CVarControlOperation::Query)
	{
		return {.Error = "Invalid CVar operation."};
	}
	const bool bValidBatchSize = !request.Entries.empty() && request.Entries.size() <= 64;
	if (!bValidBatchSize || !request.Filter.empty())
	{
		return {.Error = "Query/Set requires 1 through 64 entries and no filter."};
	}

	std::vector<PreparedCVar> batch;
	batch.reserve(request.Entries.size());
	for (const auto& entry : request.Entries)
	{
		auto* variable = registry.Find(entry.Name);
		if (variable == nullptr)
		{
			return {.Error = "unknown CVar: " + entry.Name};
		}
		if (std::ranges::find(batch, variable, &PreparedCVar::Variable) != batch.end())
		{
			return {.Error = "duplicate CVar: " + entry.Name};
		}
		std::function<void()> write;
		if (bSet)
		{
			std::string error;
			write = variable->PrepareWrite(entry.Value, error);
			if (!write)
			{
				return {.Error = "failed to set " + entry.Name + ": " + error};
			}
		}
		else if (!entry.Value.empty())
		{
			return {.Error = "Query does not accept values."};
		}
		batch.push_back({variable, std::move(write)});
	}
	if (bSet)
	{
		for (const auto& entry : batch)
		{
			entry.Write();
		}
	}
	CVarControlResult result;
	result.Values.reserve(batch.size());
	for (const auto& entry : batch)
	{
		result.Values.push_back(ReadCVar(*entry.Variable));
	}
	return result;
}
