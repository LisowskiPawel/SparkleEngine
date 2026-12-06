#include "PCH.h"

#include "Cooking/Publication/ShaderArtifactPublication.h"

#include "Cooking/Planning/Dependencies/ShaderDependencyManifest.h"
#include "Cooking/Publication/ShaderArtifactWriter.h"
#include "Cooking/Publication/ShaderDebugArtifactWriter.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Files/FileSetPublication.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "ToolOutputPaths.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"

#include <utility>

static void ValidateCompiledJobs(std::span<const ShaderCompileJob> jobs, std::span<const ShaderCompileResult> compileResults)
{
	if (jobs.size() != compileResults.size())
	{
		throw Diagnostics::Error("Shader compile results do not cover the planned jobs.");
	}
	for (std::size_t jobIndex = 0; jobIndex < jobs.size(); ++jobIndex)
	{
		const ShaderCompileJob& job = jobs[jobIndex];
		const ShaderCompileResult& result = compileResults[jobIndex];
		if (result.ShaderType != job.Request.ShaderType || result.Target != job.Request.Target || result.InputHash != job.InputHash)
		{
			throw Diagnostics::Error("Shader compile result does not match its immutable job identity.");
		}
	}
}

ShaderCookResult PublishShaderArtifacts(
    const ShaderCookPipelinePlan& plan,
    std::span<const ShaderCompileResult> compileResults,
    const ShaderCookSettings& settings,
    const std::filesystem::path& outputDirectory)
{
	ValidateCompiledJobs(plan.jobs, compileResults);
	const bool bReplaceCompleteCatalog = settings.shaderId.empty() && settings.changedVirtualPaths.empty();

	std::filesystem::path debugDirectory;
	std::vector<std::filesystem::path> publicationRoots{outputDirectory};
	if (settings.bEnableDebugInfo)
	{
		debugDirectory = Filesystem::ResolveArtifactRootPath(Filesystem::GetWorkspaceRootPath()) / "symbols" / "shaders" / Filesystem::kShowcaseName;
		publicationRoots.push_back(debugDirectory);
	}
	Files::FileSetPublisher publisher(publicationRoots);
	const std::filesystem::path& mapPath = Filesystem::GetGlobalShaderMapPath();
	const std::filesystem::path& libraryPath = Filesystem::GetCookedShaderLibraryPath();
	const std::filesystem::path stagedMapPath = Files::BuildTemporaryPath(mapPath, ".cook-generation");
	const std::filesystem::path stagedLibraryPath = Files::BuildTemporaryPath(libraryPath, ".cook-generation");
	const auto dependencyPath = SparkleTools::ShaderDependencyManifestPath(outputDirectory);
	const std::filesystem::path stagedDependencyPath = Files::BuildTemporaryPath(dependencyPath, ".cook-generation");

	const auto cleanupStagedFiles = [&]() noexcept
	{
		Files::CleanupTemporaryFile(stagedMapPath);
		Files::CleanupTemporaryFile(stagedLibraryPath);
		Files::CleanupTemporaryFile(stagedDependencyPath);
	};

	cleanupStagedFiles();

	try
	{
		ShaderArtifactWriter::Write(plan, compileResults, bReplaceCompleteCatalog, mapPath, libraryPath, stagedMapPath, stagedLibraryPath);
		const CookedShaderLibrary stagedLibrary = CookedShaderLibrary::Open(stagedLibraryPath);
		const GlobalShaderMap stagedMap = GlobalShaderMap::Open(stagedMapPath, stagedLibrary);
		ShaderCookResult result{.bHasCookedShaders = !stagedMap.GetEntries().empty()};
		ShaderDependencyManifest::Write(plan.dependencyManifest, stagedDependencyPath);
		std::vector<Files::FilePublication> files = {{stagedMapPath, mapPath}, {stagedLibraryPath, libraryPath}, {stagedDependencyPath, dependencyPath}};
		if (settings.bEnableDebugInfo)
		{
			ShaderDebugArtifactWriter debugWriter(debugDirectory);
			Files::FilePublication debugPublication = debugWriter.StageManifest(plan, compileResults, stagedMap, stagedLibrary, stagedMapPath, stagedLibraryPath);
			files.push_back(std::move(debugPublication));
			result.debugManifestPath = files.back().PublishedPath;
		}
		publisher.Admit(files);
		publisher.Publish();
		return result;
	}
	catch (...)
	{
		cleanupStagedFiles();
		throw;
	}
}
