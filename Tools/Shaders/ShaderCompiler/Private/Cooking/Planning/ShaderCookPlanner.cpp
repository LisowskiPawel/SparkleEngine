#include "PCH.h"

#include "Cooking/Planning/ShaderCookPlanner.h"

#include "Compiler/ShaderSourceMountTable.h"
#include "Cooking/Planning/Dependencies/ShaderDependencyManifest.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <unordered_set>

std::vector<std::size_t> SelectShadersForCook(const ShaderCookSettings& settings, const ShaderDependencyManifest& dependencyManifest, const ShaderContractCatalog& catalog)
{
	const std::uint32_t selectionCount = static_cast<std::uint32_t>(!settings.shaderId.empty()) + static_cast<std::uint32_t>(!settings.changedVirtualPaths.empty());
	if (selectionCount > 1)
	{
		throw Diagnostics::Error("Use one shader cook selection: shader id or changed virtual paths.");
	}

	std::unordered_set<ShaderTypeId> affectedShaderTypes;
	if (!settings.changedVirtualPaths.empty())
	{
		const auto& sourceMounts = ShaderSourceMountTable::WorkspaceMounts();
		std::vector<std::string> canonicalChangedPaths;
		canonicalChangedPaths.reserve(settings.changedVirtualPaths.size());
		for (const std::string& changedPath : settings.changedVirtualPaths)
		{
			canonicalChangedPaths.push_back(sourceMounts.CanonicalizeVirtualPath(changedPath));
		}
		std::ranges::sort(canonicalChangedPaths);
		canonicalChangedPaths.erase(std::unique(canonicalChangedPaths.begin(), canonicalChangedPaths.end()), canonicalChangedPaths.end());
		affectedShaderTypes = dependencyManifest.SelectAffectedShaderTypes(canonicalChangedPaths);
	}

	std::vector<std::size_t> selectedShaders;
	for (std::size_t index = 0; index < catalog.size(); ++index)
	{
		const ShaderContract& contract = catalog[index];
		if (!settings.shaderId.empty() && contract.shaderName != settings.shaderId)
		{
			continue;
		}
		if (!settings.changedVirtualPaths.empty() && !affectedShaderTypes.contains(contract.shaderTypeId))
		{
			continue;
		}

		selectedShaders.push_back(index);
	}
	if (!settings.shaderId.empty() && selectedShaders.empty())
	{
		throw Diagnostics::Error(std::format("Unknown registered shader '{}'.", settings.shaderId));
	}
	return selectedShaders;
}
