#include "BuildTextureCookRequests.h"
#include "Cooking/CookImportedScene.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "CookTaskRange.h"
#include "MaterialCooker.h"
#include "SourceSceneImporter.h"
#include "TextureCookRequestList.h"
#include "Cooking/DefaultTextureCookRequestBuilder.h"

#include <utility>

struct SceneTextureRequests final
{
	std::vector<TextureCookRequest> requests;
	CookFiles inputs;
	std::exception_ptr failure;
};

struct TextureRequestBuild final
{
	std::span<const AssetCookerSceneEntry> scenes;
	std::span<SceneTextureRequests> results;
	std::uint64_t observedBefore;
};

static void CollectSceneRequestRange(std::uint32_t begin, std::uint32_t end, std::uint32_t, void* context) noexcept
{
	auto& build = *static_cast<TextureRequestBuild*>(context);
	for (auto index = begin; index < end; ++index)
	{
		auto& result = build.results[index];
		try
		{
			const auto& entry = build.scenes[index];
			const ImportedScene scene = ImportSourceScene(entry.sourcePath, entry.requiredAnimation);
			result.requests = MaterialCooker::CollectTextureCookRequests(scene.materials);
			result.inputs = ObserveSceneInputs(scene, build.observedBefore);
		}
		catch (...)
		{
			result.failure = std::current_exception();
		}
	}
}

static void AppendProjectTextureCookRequests(const std::filesystem::path& projectRoot, TextureCookRequestSet& requests)
{
	const auto requestPath = projectRoot / "TextureCookRequests.txt";
	if (!std::filesystem::exists(requestPath))
	{
		return;
	}

	const auto& cookedRoot = Filesystem::GetCookedTextureRootPath();
	for (TextureCookRequest& request : LoadTextureCookRequestList(requestPath))
	{
		request.sourcePath = projectRoot / request.sourcePath;
		request.outputPath = cookedRoot / request.outputPath;
		if (!Paths::IsUnderRoot(request.sourcePath, projectRoot) || !Paths::IsUnderRoot(request.outputPath, cookedRoot))
		{
			throw Diagnostics::Error("Texture request paths must stay under the project and cooked texture roots: " + requestPath.string());
		}
		requests.Add(request);
	}
}

ShowcaseTextureRequests BuildTextureCookRequests(const ShowcaseCookPlan& plan)
{
	TextureCookRequestSet requestSet;
	std::vector<SceneTextureRequests> scenes(plan.sceneEntries.size());
	TextureRequestBuild build{plan.sceneEntries, scenes, plan.observedBefore};
	auto inputs = plan.inputs;
	const std::filesystem::path requestPath[]{plan.projectRoot / "TextureCookRequests.txt"};
	inputs.merge(ObserveCookFiles(requestPath, plan.observedBefore));
	Cooking::RunCookRange(scenes.size(), Cooking::CookWorkerCount(), CollectSceneRequestRange, &build);
	for (std::size_t index = 0; index < scenes.size(); ++index)
	{
		auto& scene = scenes[index];
		if (scene.failure)
		{
			RethrowScenePreparationFailure(scene.failure, plan.sceneEntries[index].sourcePath);
		}
		for (const auto& request : scene.requests)
		{
			requestSet.Add(request);
		}
		inputs.merge(scene.inputs);
	}

	AppendDefaultTextureCookRequests(requestSet);
	AppendProjectTextureCookRequests(plan.projectRoot, requestSet);
	return ShowcaseTextureRequests{requestSet.ReleaseRequests(), std::move(inputs)};
}
