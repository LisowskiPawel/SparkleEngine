#include "SparkleLauncher/BuildWorkspaceOperations.h"

#include "SparkleLauncher/BuildProfileCatalog.h"

#include <algorithm>

namespace SparkleLauncher
{
	std::vector<std::string> ResolveWorkspaceBuildTargets(const BuildWorkspaceOperationPlan& plan, BuildWorkspaceScope scope)
	{
		switch (scope)
		{
			case BuildWorkspaceScope::CookTools:
				return {"SparkleCookTools"};
			case BuildWorkspaceScope::Editor:
			case BuildWorkspaceScope::Game:
			{
				const std::string& profileName = scope == BuildWorkspaceScope::Editor ? plan.Request.EditorProfile : plan.Request.GameProfile;
				const std::optional<BuildProfile> profile = FindBuildProfile(profileName);
				if (!profile.has_value())
				{
					return {};
				}
				return {ShowcaseTargetName(*profile)};
			}
		}
		return {};
	}

	bool HasSelectedBuildScope(const BuildWorkspaceOperationRequest& request, BuildWorkspaceScope scope)
	{
		return std::find(request.SelectedScopes.begin(), request.SelectedScopes.end(), scope) != request.SelectedScopes.end();
	}

	bool TryParseBuildWorkspaceScope(std::string_view text, BuildWorkspaceScope& outScope)
	{
		if (text == "editor")
		{
			outScope = BuildWorkspaceScope::Editor;
			return true;
		}
		if (text == "game")
		{
			outScope = BuildWorkspaceScope::Game;
			return true;
		}
		if (text == "cook-tools")
		{
			outScope = BuildWorkspaceScope::CookTools;
			return true;
		}
		return false;
	}
}
