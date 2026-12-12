#include "PCH.h"

#include "Core/Public/Console/CVarControl.h"
#include "Core/Public/Console/CVar.h"
#include "Core/Public/Console/CVarRegistry.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogCoreCVarControl, "Core.Console.Control");

static bool CollectFilteredCVars(ConsoleVariableRegistry& registry, const CVarControlRequest& request, std::vector<ConsoleVariableBase*>& variables, std::string& outError)
{
	if (!request.Entries.empty())
	{
		outError = "List does not accept entries.";
		return false;
	}
	const bool bUnfiltered = request.Filter.empty();
	for (ConsoleVariableBase* variable : registry.GetVariables())
	{
		const bool bMatchesNameOrUnfiltered = bUnfiltered || Strings::ContainsIgnoreCase(variable->GetName(), request.Filter);
		const bool bMatchesDescription = !bMatchesNameOrUnfiltered && Strings::ContainsIgnoreCase(variable->GetDescription(), request.Filter);
		if (bMatchesNameOrUnfiltered || bMatchesDescription)
		{
			variables.push_back(variable);
		}
	}
	return true;
}

static bool ResolveCVarControlVariables(ConsoleVariableRegistry& registry, const CVarControlRequest& request, std::vector<ConsoleVariableBase*>& variables, std::string& outError)
{
	if (request.Operation == CVarControlOperation::List)
	{
		return CollectFilteredCVars(registry, request, variables, outError);
	}

	constexpr std::size_t maximumBatchSize = 64;
	const bool bIsQuery = request.Operation == CVarControlOperation::Query;
	const bool bIsSet = request.Operation == CVarControlOperation::Set;
	if (!bIsQuery && !bIsSet)
	{
		outError = "Invalid CVar operation.";
		return false;
	}
	const bool bHasEntries = !request.Entries.empty();
	const bool bWithinBatchLimit = request.Entries.size() <= maximumBatchSize;
	const bool bValidBatchSize = bHasEntries && bWithinBatchLimit;
	const bool bHasFilter = !request.Filter.empty();
	if (!bValidBatchSize || bHasFilter)
	{
		outError = "Query/Set requires 1 through 64 entries and no filter.";
		return false;
	}
	variables.reserve(request.Entries.size());
	for (const CVarControlEntry& entry : request.Entries)
	{
		ConsoleVariableBase* variable = registry.Find(entry.Name);
		if (variable == nullptr)
		{
			outError = "unknown CVar: " + entry.Name;
			return false;
		}
		if (std::ranges::find(variables, variable) != variables.end())
		{
			outError = "duplicate CVar: " + entry.Name;
			return false;
		}
		if (bIsSet)
		{
			std::string error;
			if (!variable->ValidateValueFromString(entry.Value, error))
			{
				outError = "failed to set " + entry.Name + ": " + error;
				return false;
			}
		}
		else if (!entry.Value.empty())
		{
			outError = "Query does not accept values.";
			return false;
		}
		variables.push_back(variable);
	}
	return true;
}

static void CommitCVarControlValues(const CVarControlRequest& request, const std::vector<ConsoleVariableBase*>& variables)
{
	// Validation and assignment use the same pure parser and immutable text.
	// The host executes this entire operation between frames.
	for (std::size_t index = 0; index < variables.size(); ++index)
	{
		std::string error;
		if (!variables[index]->TrySetValueFromString(request.Entries[index].Value, error))
		{
			Diagnostics::Fatal(LogCoreCVarControl, __FILE__, __LINE__, "Previously validated CVar input failed during commit: " + error);
		}
	}
}

static void ReadCVarControlValues(const std::vector<ConsoleVariableBase*>& variables, CVarControlResult& result)
{
	result.Values.reserve(variables.size());
	for (const ConsoleVariableBase* variable : variables)
	{
		CVarControlValue value{
		    .Name = std::string(variable->GetName()),
		    .Value = variable->GetValueAsString(),
		    .Type = variable->GetValueTypeName(),
		    .Description = std::string(variable->GetDescription())};

		result.Values.push_back(std::move(value));
	}
}

CVarControlResult ExecuteCVarControl(ConsoleVariableRegistry& registry, CVarControlRequest request)
{
	CVarControlResult result;
	std::vector<ConsoleVariableBase*> variables;
	if (!ResolveCVarControlVariables(registry, request, variables, result.Error))
	{
		return result;
	}
	if (request.Operation == CVarControlOperation::Set)
	{
		CommitCVarControlValues(request, variables);
	}
	ReadCVarControlValues(variables, result);
	return result;
}
