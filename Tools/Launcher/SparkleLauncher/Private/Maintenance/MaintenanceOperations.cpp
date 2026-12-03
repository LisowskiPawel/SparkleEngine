#include "SparkleLauncher/MaintenanceOperations.h"

#include <algorithm>

namespace SparkleLauncher
{
	std::span<const CleanScopeOption> CleanScopeOptions() noexcept
	{
		static constexpr CleanScopeOption options[]{
		    {CleanScope::All, "all", "All"},
		    {CleanScope::Content, "content", "Content"},
		    {CleanScope::NativeCompilation, "native", "Native compilation artifacts"},
		    {CleanScope::ThirdPartyCompilation, "third-party", "Third-party compilation artifacts"},
		};
		return options;
	}

	bool CleanScopeRequiresContent(CleanScope scope) noexcept
	{
		return scope == CleanScope::All || scope == CleanScope::Content;
	}

	bool TryParseCleanScope(std::string_view text, CleanScope& outScope) noexcept
	{
		for (const auto& option : CleanScopeOptions())
		{
			if (option.Id == text)
			{
				outScope = option.Scope;
				return true;
			}
		}
		return false;
	}

	const std::vector<MaintenanceOperationDefinition>& GetMaintenanceOperationDefinitions()
	{
		static const std::vector<MaintenanceOperationDefinition> definitions = {
		    {"workspace.clean", "Clean Workspace", "Remove generated files for the selected confirmed scope."},
		};

		return definitions;
	}

	const MaintenanceOperationDefinition* FindMaintenanceOperationDefinition(std::string_view operationId)
	{
		const std::vector<MaintenanceOperationDefinition>& definitions = GetMaintenanceOperationDefinitions();
		const auto found = std::find_if(definitions.begin(), definitions.end(), [operationId](const MaintenanceOperationDefinition& definition) { return definition.Id == operationId; });
		return found == definitions.end() ? nullptr : &*found;
	}

}
