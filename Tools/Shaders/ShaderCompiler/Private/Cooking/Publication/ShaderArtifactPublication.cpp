#include "Cooking/Publication/ShaderArtifactPublication.h"

#include "Cooking/Planning/Dependencies/ShaderDependencyManifest.h"
#include "Cooking/Publication/ShaderArtifactWriter.h"
#include "Cooking/Publication/ShaderDebugArtifactWriter.h"
#include "Cooking/ShaderCookSettings.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "ToolOutputPaths.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"

#include <algorithm>

ShaderCookResult PublishShaderArtifacts(const ShaderCookPipelinePlan& plan, const ShaderCompileBatch& compileResults, const ShaderCookSettings& settings, const std::filesystem::path& outputDirectory)
{
	std::filesystem::path debugDirectory;
	std::vector<std::filesystem::path> publicationRoots{outputDirectory};
	if (settings.bEnableDebugInfo)
	{
		debugDirectory = Filesystem::GetCookedShaderSymbolsRootPath();
		publicationRoots.push_back(debugDirectory);
	}
	Files::FileSetPublisher publisher(publicationRoots);
	const std::filesystem::path& mapPath = Filesystem::GetGlobalShaderMapPath();
	const std::filesystem::path& libraryPath = Filesystem::GetCookedShaderLibraryPath();
	const auto dependencyPath = SparkleTools::ShaderDependencyManifestPath(outputDirectory);
	const auto mapOutput = publisher.StageFile(mapPath);
	const auto libraryOutput = publisher.StageFile(libraryPath);
	const auto dependencyOutput = publisher.StageFile(dependencyPath);

	const bool bFullCatalog = settings.shaderId.empty() && settings.changedVirtualPaths.empty();
	const auto& targets = settings.targets;
	const bool bBuildsDxil = std::ranges::find(targets, GetRuntimeShaderTarget(ShaderBinaryFormat::Dxil)) != targets.end();
	const bool bBuildsSpirV = std::ranges::find(targets, GetRuntimeShaderTarget(ShaderBinaryFormat::SpirV)) != targets.end();
	const bool bBuildsBothRuntimeTargets = bBuildsDxil && bBuildsSpirV;
	const bool bCanRebuildWithoutAcceptedEntries = bFullCatalog && bBuildsBothRuntimeTargets;
	const bool bRetainAcceptedEntries = !bCanRebuildWithoutAcceptedEntries
		&& (!bFullCatalog || std::filesystem::exists(mapPath) || std::filesystem::exists(libraryPath));
	ShaderArtifactWriter::Write(plan, compileResults, bRetainAcceptedEntries, mapOutput, libraryOutput);
	const CookedShaderLibrary stagedLibrary = CookedShaderLibrary::Open(libraryOutput.StagedPath);
	const GlobalShaderMap stagedMap = GlobalShaderMap::Open(mapOutput.StagedPath, stagedLibrary);
	ShaderCookResult result{.bHasCookedShaders = !stagedMap.GetEntries().empty()};
	ShaderDependencyManifest::Write(plan.dependencyManifest, dependencyOutput.StagedPath);
	if (settings.bEnableDebugInfo)
	{
		ShaderDebugArtifactWriter debugWriter(debugDirectory);
		result.debugManifestPath = debugWriter.StageManifest(plan, compileResults, stagedMap, stagedLibrary, mapOutput.StagedPath, libraryOutput.StagedPath, publisher);
	}
	publisher.Publish();
	return result;
}
