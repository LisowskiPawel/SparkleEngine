// Replaces the accepted cooked shader set as a whole, so readers never observe a half-written cook.

#include "Cooking/Artifacts/ReplaceShaderArtifacts.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Cooking/Artifacts/ShaderDebugArtifactWriter.h"
#include "Cooking/Planning/ShaderCookPlan.h"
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
		const auto runtimeShaderTarget = GetRuntimeShaderTarget(format);
		const bool bMatches = std::ranges::find(settings.Targets, runtimeShaderTarget) != settings.Targets.end();
		return bMatches;
	};

	const bool bSelectsFullCatalog = settings.SelectsFullCatalog();
	if (!bSelectsFullCatalog)
	{
		return true;
	}

	const bool bAllRuntimeTargets = selects(ShaderBinaryFormat::Dxil) && selects(ShaderBinaryFormat::SpirV);
	const bool bRetainsAcceptedEntries = !bAllRuntimeTargets && std::filesystem::exists(mapPath);
	return bRetainsAcceptedEntries;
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

	SparkleTools::StagedFileSet stagedFiles(roots);
	const SparkleTools::StagedFile map = stagedFiles.StageFile(shaderRoot / kGlobalShaderMapFileName);
	const SparkleTools::StagedFile library = stagedFiles.StageFile(shaderRoot / kCookedShaderLibraryFileName);
	const auto shaderDependenciesPath = GetShaderDependenciesPath(shaderRoot);
	const SparkleTools::StagedFile dependencies = stagedFiles.StageFile(shaderDependenciesPath);

	const bool bRetainAcceptedEntries = RetainsAcceptedEntries(settings, map.FinalPath);
	WriteShaderArtifacts(plan, results, bRetainAcceptedEntries, map, library);

	// The runtime reader admits the staged pair before it replaces the accepted pair; an unreadable pair throws here.
	const CookedShaderLibrary stagedLibrary = CookedShaderLibrary::Open(library.StagedPath);
	GlobalShaderMap::Open(map.StagedPath, stagedLibrary);
	WriteShaderDependencies(dependencies.StagedPath, plan.Dependencies);

	std::filesystem::path manifest;
	if (settings.bEnableDebugInfo)
	{
		manifest = ShaderDebugArtifactWriter(symbolRoot).StageManifest(plan, results, sources, map.StagedPath, library.StagedPath, stagedFiles);
	}

	stagedFiles.Commit();

	const bool bManifestEmpty = manifest.empty();
	if (!bManifestEmpty)
	{
		const auto& nativeManifest = manifest.native();
		const std::string manifestText = Strings::ToNarrow(nativeManifest);
		std::cout << "SPARKLE_SHADER_EXPORT " << nlohmann::json(manifestText).dump() << std::endl;
	}
}
