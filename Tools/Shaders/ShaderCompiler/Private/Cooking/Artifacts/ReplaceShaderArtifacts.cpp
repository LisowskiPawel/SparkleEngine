// Replaces the accepted cooked shader set as a whole, so readers never observe a half-written cook.

#include "Cooking/Artifacts/ReplaceShaderArtifacts.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Files/StagedFileSet.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Cooking/Artifacts/ShaderArtifactWriter.h"
#include "Cooking/Artifacts/ShaderDebugArtifactWriter.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <iostream>

// A complete runtime cook also replaces accepted outputs that can no longer be read.
static bool RetainsAcceptedEntries(const ShaderCookSettings& settings, const std::filesystem::path& mapPath)
{
	const auto selects = [&settings](ShaderBinaryFormat format)
	{
		return std::ranges::find(settings.targets, GetRuntimeShaderTarget(format)) != settings.targets.end();
	};
	if (!settings.SelectsFullCatalog())
	{
		return true;
	}
	const bool bAllRuntimeTargets = selects(ShaderBinaryFormat::Dxil) && selects(ShaderBinaryFormat::SpirV);
	return !bAllRuntimeTargets && std::filesystem::exists(mapPath);
}

void ReplaceShaderArtifacts(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, const ShaderSourceSnapshot& sources, const ShaderCookSettings& settings)
{
	const std::filesystem::path shaderRoot = Filesystem::GetCookedShaderRootPath();
	const std::filesystem::path symbolRoot = Filesystem::GetCookedShaderSymbolsRootPath();
	std::vector<std::filesystem::path> roots{shaderRoot};
	if (settings.bEnableDebugInfo)
	{
		roots.push_back(symbolRoot);
	}
	Files::StagedFileSet stagedFiles(roots);
	const Files::StagedFile map = stagedFiles.StageFile(Filesystem::GetGlobalShaderMapPath());
	const Files::StagedFile library = stagedFiles.StageFile(Filesystem::GetCookedShaderLibraryPath());
	const Files::StagedFile dependencies = stagedFiles.StageFile(GetShaderDependenciesPath(shaderRoot));

	const bool bRetainAcceptedEntries = RetainsAcceptedEntries(settings, map.FinalPath);
	WriteShaderArtifacts(plan, results, bRetainAcceptedEntries, map, library);
	// The runtime reader admits the staged pair before it replaces the accepted pair; an unreadable pair throws here.
	const CookedShaderLibrary stagedLibrary = CookedShaderLibrary::Open(library.StagedPath);
	GlobalShaderMap::Open(map.StagedPath, stagedLibrary);
	WriteShaderDependencies(dependencies.StagedPath, plan.dependencies);
	if (!settings.bEnableDebugInfo)
	{
		stagedFiles.Commit();
		return;
	}

	const std::filesystem::path manifest = ShaderDebugArtifactWriter(symbolRoot).StageManifest(plan, results, sources, map.StagedPath, library.StagedPath, stagedFiles);
	stagedFiles.Commit();
	std::cout << "SPARKLE_SHADER_EXPORT " << nlohmann::json(Strings::ToNarrow(manifest.native())).dump() << std::endl;
}
