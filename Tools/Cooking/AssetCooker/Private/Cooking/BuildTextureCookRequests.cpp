#include "BuildTextureCookRequests.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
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
};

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
	auto inputs = plan.inputs;
	const std::filesystem::path requestPath[]{plan.projectRoot / "TextureCookRequests.txt"};
	inputs.merge(ObserveCookFiles(requestPath, plan.observedBefore));
	Cooking::RunCookRange(
	    "Scenes scanned for textures",
	    scenes.size(),
	    Cooking::CookWorkerCount(),
	    [&](std::size_t index)
	    {
		    const auto& entry = plan.sceneEntries[index];
		    const auto scene = ImportSourceScene(entry.sourcePath, entry.requiredAnimation);
		    scenes[index].requests = MaterialCooker::CollectTextureCookRequests(scene.materials);
		    scenes[index].inputs = ObserveSceneInputs(scene, plan.observedBefore);
	    },
	    [&](std::size_t index) -> const std::filesystem::path& { return plan.sceneEntries[index].sourcePath; });

	for (auto& scene : scenes)
	{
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
