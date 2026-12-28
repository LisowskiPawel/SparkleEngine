// Lists every texture the planned scenes and the engine defaults need cooked.

#include "AssetCookStages.h"
#include "CookRecord.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "CookTaskRange/Public/CookTaskRange.h"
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
	const auto [existing, bInserted] = requests.try_emplace(request.outputPath, request);
	if (!bInserted && existing->second != request)
	{
		throw Diagnostics::Error(std::format("Texture cook requests disagree about output '{}'.", Strings::ToNarrow(request.outputPath.native())));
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
		if (directory == Filesystem::GetProjectPath())
		{
			const auto sky = plan.skySources.find(request.outputPath);
			if (sky == plan.skySources.end())
			{
				continue;
			}
			sourceRoot = sky->second;
		}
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
			const ImportedScene scene = ImportSourceScene(entry.sourcePath, entry.requiredAnimation);
			const std::scoped_lock lock(mutex);
			for (const std::filesystem::path& source : scene.sourceFiles)
			{
				RecordCookSource(record, source);
			}
			for (const TextureCookRequest& request : MaterialCooker::CollectTextureCookRequests(scene.materials))
			{
				if (request.sourcePath.parent_path() == EmbeddedImageDirectory())
				{
					RecordCookProduct(record, {.StagedPath = request.sourcePath, .FinalPath = request.sourcePath});
				}
				AddRequest(requests, request);
			}
		},
		[&](std::size_t index) -> std::filesystem::path { return plan.scenes[index].sourcePath; });
}

std::vector<TextureCookRequest> CollectTextureCookRequests(const ShowcaseCookPlan& plan, const std::filesystem::path& cache)
{
	const std::filesystem::path requestsPath = cache / "TextureRequests.json";
	const std::filesystem::path recordPath = cache / "TextureRequests.record.json";
	CookRecord record = StartCookRecord();
	for (const auto& scene : plan.scenes)
	{
		RecordCookSource(record, scene.levelPath);
		RecordCookSource(record, scene.recipePath);
	}
	if (IsCookCurrent(recordPath, record))
	{
		return LoadTextureCookRequests(requestsPath);
	}

	TextureCookRequestSet requestSet;
	AddAuthoredRequests(Filesystem::GetEnginePath(), plan, requestSet, record);
	AddAuthoredRequests(Filesystem::GetProjectPath(), plan, requestSet, record);
	AddSceneRequests(plan, requestSet, record);

	const auto requestView = requestSet | std::views::values;
	const std::vector<TextureCookRequest> requests(requestView.begin(), requestView.end());
	WriteTextureCookRequests(requestsPath, requests);
	RecordCookProduct(record, {.StagedPath = requestsPath, .FinalPath = requestsPath});
	WriteCookRecord(recordPath, record);
	return requests;
}
