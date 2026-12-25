#include "Cooking/Publication/ShaderArtifactPublication.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Cooking/Publication/ShaderArtifactWriter.h"
#include "Cooking/Publication/ShaderDebugArtifactWriter.h"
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

void PublishShaderArtifacts(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, const ShaderSourceSnapshot& sources, const ShaderCookSettings& settings)
{
	const auto& shaderRoot = Filesystem::GetCookedShaderRootPath();
	const auto& symbolRoot = Filesystem::GetCookedShaderSymbolsRootPath();
	std::vector<std::filesystem::path> roots{shaderRoot};
	if (settings.bEnableDebugInfo)
	{
		roots.push_back(symbolRoot);
	}
	Files::FileSetPublisher publisher(roots);
	const auto map = publisher.StageFile(Filesystem::GetGlobalShaderMapPath());
	const auto library = publisher.StageFile(Filesystem::GetCookedShaderLibraryPath());
	const auto dependencies = publisher.StageFile(GetShaderDependenciesPath(shaderRoot));

	const bool bRetainAcceptedEntries = RetainsAcceptedEntries(settings, map.PublishedPath);
	ShaderArtifactWriter::Write(plan, results, bRetainAcceptedEntries, map, library);
	// Admit the staged pair through the runtime reader before it replaces the accepted pair.
	const auto stagedLibrary = CookedShaderLibrary::Open(library.StagedPath);
	(void) GlobalShaderMap::Open(map.StagedPath, stagedLibrary);
	WriteShaderDependencies(dependencies.StagedPath, plan.dependencies);
	if (!settings.bEnableDebugInfo)
	{
		publisher.Publish();
		return;
	}

	const auto manifest = ShaderDebugArtifactWriter(symbolRoot).StageManifest(plan, results, sources, map.StagedPath, library.StagedPath, publisher);
	publisher.Publish();
	std::cout << "SPARKLE_SHADER_EXPORT " << nlohmann::json(Strings::ToNarrow(manifest.native())).dump() << std::endl;
}
