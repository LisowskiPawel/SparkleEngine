// Lists every texture the planned scenes and the engine defaults need cooked.

#include "AssetCookStages.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "CookTaskRange/Public/CookTaskRange.h"
#include "ImportPlannedScene.h"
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
	const auto [existing, bInserted] = requests.try_emplace(request.outputPath, request);
	if (!bInserted && existing->second != request)
	{
		throw Diagnostics::Error(std::format("Texture cook requests disagree about output '{}'.", Strings::ToNarrow(request.outputPath.native())));
	}
}

static void AddAuthoredRequests(const std::filesystem::path& sourceRoot, TextureCookRequestSet& requests, CookRecord& record)
{
	const std::filesystem::path cookedRoot = Filesystem::GetCookedTextureRootPath();
	const std::filesystem::path requestPath = sourceRoot / "TextureCookRequests.json";
	RecordCookSource(record, requestPath);
	for (TextureCookRequest& request : LoadTextureCookRequests(requestPath))
	{
		request.sourcePath = sourceRoot / request.sourcePath;
		request.outputPath = cookedRoot / request.outputPath;
		if (!Paths::IsUnderRoot(request.sourcePath, sourceRoot) || !Paths::IsUnderRoot(request.outputPath, cookedRoot))
		{
			throw Diagnostics::Error("Texture request paths must stay under the source and cooked texture roots: " + requestPath.string());
		}
		AddRequest(requests, request);
	}
}

static void AddSceneRequests(const ShowcaseCookPlan& plan, TextureCookRequestSet& requests, CookRecord& record)
{
	std::mutex mutex;
	RunCookRange(
		"Scene textures",
		plan.scenes.size(),
		[&](std::size_t index)
		{
			const SceneCookEntry& entry = plan.scenes[index];
			const ImportedScene scene = ImportPlannedScene(entry);
			const std::scoped_lock lock(mutex);
			RecordCookSource(record, entry.levelPath);
			for (const std::filesystem::path& source : scene.sourceFiles)
			{
				RecordCookSource(record, source);
			}
			for (const TextureCookRequest& request : MaterialCooker::CollectTextureCookRequests(scene.materials))
			{
				AddRequest(requests, request);
			}
		},
		[&](std::size_t index) -> std::filesystem::path { return plan.scenes[index].sourcePath; });
}

std::vector<TextureCookRequest> CollectTextureCookRequests(const ShowcaseCookPlan& plan, const std::filesystem::path& cache)
{
	const std::filesystem::path requestsPath = cache / "TextureRequests.json";
	const std::filesystem::path recordPath = cache / "TextureRequests.record.json";
	if (IsCookCurrent(recordPath))
	{
		return LoadTextureCookRequests(requestsPath);
	}

	CookRecord record = StartCookRecord();
	RecordCookSource(record, plan.catalogPath);
	TextureCookRequestSet requestSet;
	AddAuthoredRequests(Filesystem::GetEnginePath(), requestSet, record);
	AddAuthoredRequests(Filesystem::GetProjectPath(), requestSet, record);
	AddSceneRequests(plan, requestSet, record);

	const auto requestView = requestSet | std::views::values;
	const std::vector<TextureCookRequest> requests(requestView.begin(), requestView.end());
	WriteTextureCookRequests(requestsPath, requests);
	RecordCookProduct(record, {.StagedPath = requestsPath, .FinalPath = requestsPath});
	WriteCookRecord(recordPath, record);
	return requests;
}
