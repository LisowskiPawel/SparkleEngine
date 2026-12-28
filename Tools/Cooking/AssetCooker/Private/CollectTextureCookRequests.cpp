// Lists every texture the planned scenes and the engine defaults need cooked.

#include "AssetCookStages.h"
#include "CookRecord.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "CookExecution/Public/CookTaskRange.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "MaterialCooker/Public/MaterialCooker.h"

#include <format>
#include <map>
#include <mutex>
#include <ranges>

// Requests in output order. Equal requests share one output.
using TextureCookRequestSet = std::map<std::filesystem::path, TextureCookRequest>;

static void AddRequest(TextureCookRequestSet& requests, const TextureCookRequest& request)
{
	const auto [existing, bInserted] = requests.try_emplace(request.OutputPath, request);
	const bool bConflictingRequest = !bInserted && existing->second != request;
	if (bConflictingRequest)
	{
		const auto& nativeOutputPath = request.OutputPath.native();
		const std::string requestText = Strings::ToNarrow(nativeOutputPath);
		const std::string message = std::format("Texture cook requests disagree about output '{}'.", requestText);
		throw Diagnostics::Error(message);
	}
}

static void AddAuthoredRequests(const std::filesystem::path& directory, const ShowcaseCookPlan& plan, TextureCookRequestSet& requests, CookRecord& record)
{
	const std::filesystem::path cookedRoot = Filesystem::GetCookedTextureRootPath();
	const std::filesystem::path requestPath = directory / "TextureCookRequests.json";
	RecordCookSource(record, requestPath);

	for (TextureCookRequest& request : LoadTextureCookRequests(requestPath))
	{
		auto sourceRoot = directory;
		const bool bDirectoryMatches = directory == Filesystem::GetProjectPath();
		if (bDirectoryMatches)
		{
			const auto sky = plan.SkySources.find(request.OutputPath);
			const bool bMissingSky = sky == plan.SkySources.end();
			if (bMissingSky)
			{
				continue;
			}

			sourceRoot = sky->second;
		}

		request.SourcePath = sourceRoot / request.SourcePath;
		request.OutputPath = cookedRoot / request.OutputPath;
		const bool bInvalidPath = !Paths::IsUnderRoot(request.SourcePath, sourceRoot) || !Paths::IsUnderRoot(request.OutputPath, cookedRoot);
		if (bInvalidPath)
		{
			throw Diagnostics::Error("Texture request paths must stay under the source and cooked texture roots: " + requestPath.string());
		}

		AddRequest(requests, request);
	}
}

static void AddSceneRequests(const ShowcaseCookPlan& plan, TextureCookRequestSet& requests, CookRecord& record)
{
	std::mutex mutex;
	const auto sceneCount = plan.Scenes.size();
	RunCookRange(
		"Scene textures",
		sceneCount,
		[&](std::size_t index)
		{
			const ProjectScene& entry = plan.Scenes[index];
			const ImportedScene scene = ImportSourceScene(entry.SourcePath, entry.ImportSettings);
			const auto textures = MaterialCooker::CollectTextureCookRequests(scene.Materials);

			const std::scoped_lock lock(mutex);
			for (const std::filesystem::path& source : scene.SourceFiles)
			{
				RecordCookSource(record, source);
			}

			for (const TextureCookRequest& request : textures)
			{
				const bool bIsEmbeddedImage = IsEmbeddedImage(request.SourcePath);
				if (bIsEmbeddedImage)
				{
					RecordCookProduct(record, {.StagedPath = request.SourcePath, .FinalPath = request.SourcePath});
				}

				AddRequest(requests, request);
			}
		},
		[&](std::size_t index) -> std::filesystem::path { return plan.Scenes[index].SourcePath; });
}

std::vector<TextureCookRequest> CollectTextureCookRequests(const ShowcaseCookPlan& plan, const std::filesystem::path& cache)
{
	const std::filesystem::path requestsPath = cache / "TextureRequests.json";
	const std::filesystem::path recordPath = cache / "TextureRequests.record.json";

	CookRecord record = StartCookRecord();
	for (const auto& scene : plan.Scenes)
	{
		RecordCookSource(record, scene.LevelPath);
		RecordCookSource(record, scene.RecipePath);
	}

	const bool bIsCookCurrent = IsCookCurrent(recordPath, record);
	if (bIsCookCurrent)
	{
		auto collectTextureCookRequests = LoadTextureCookRequests(requestsPath);
		return collectTextureCookRequests;
	}

	TextureCookRequestSet requestSet;
	const auto enginePath = Filesystem::GetEnginePath();
	AddAuthoredRequests(enginePath, plan, requestSet, record);
	const auto projectPath = Filesystem::GetProjectPath();
	AddAuthoredRequests(projectPath, plan, requestSet, record);
	AddSceneRequests(plan, requestSet, record);

	const auto requestView = requestSet | std::views::values;
	const std::vector<TextureCookRequest> requests(requestView.begin(), requestView.end());
	WriteTextureCookRequests(requestsPath, requests);
	RecordCookProduct(record, {.StagedPath = requestsPath, .FinalPath = requestsPath});
	WriteCookRecord(recordPath, record);

	return requests;
}
