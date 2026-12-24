#include "Cooking/BuildTextureCookRequests.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "CookTaskRange/Public/CookTaskRange.h"
#include "MaterialCooker/Public/MaterialCooker.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "TextureCooker/Public/TextureCookRequestList.h"

#include <algorithm>
#include <ranges>
#include <utility>

static void RequireDefaultTextureRequests(std::span<const TextureCookRequest> authored)
{
	const auto& cookedRoot = Filesystem::GetCookedTextureRootPath();
	for (const char* path : DefaultTexturePaths)
	{
		const auto output = cookedRoot / path;
		if (std::ranges::find(authored, output, &TextureCookRequest::outputPath) == authored.end())
		{
			throw Diagnostics::Error("Engine texture requests are missing a required default: " + output.string());
		}
	}
}

static void AppendAuthoredTextureCookRequests(const std::filesystem::path& sourceRoot, bool bRequireDefaults, CookFiles& inputs, std::int64_t observedBefore, TextureCookRequestSet& requests)
{
	const auto& [requestPath, state] = RecordCookInput(inputs, sourceRoot / "TextureCookRequests.json", observedBefore);
	const bool bOptionalMissing = !bRequireDefaults && state.written == 0;
	if (bOptionalMissing && !std::filesystem::exists(requestPath))
	{
		return;
	}

	const auto& cookedRoot = Filesystem::GetCookedTextureRootPath();
	auto authored = LoadTextureCookRequestList(requestPath);
	for (TextureCookRequest& request : authored)
	{
		request.sourcePath = sourceRoot / request.sourcePath;
		request.outputPath = cookedRoot / request.outputPath;
		if (!Paths::IsUnderRoot(request.sourcePath, sourceRoot) || !Paths::IsUnderRoot(request.outputPath, cookedRoot))
		{
			throw Diagnostics::Error("Texture request paths must stay under the source and cooked texture roots: " + requestPath.string());
		}
		AddTextureCookRequest(requests, request);
	}
	if (bRequireDefaults)
	{
		RequireDefaultTextureRequests(authored);
	}
}

ShowcaseTextureRequests BuildTextureCookRequests(const ShowcaseCookPlan& plan)
{
	TextureCookRequestSet requestSet;
	std::vector<ShowcaseTextureRequests> scenes(plan.sceneEntries.size());
	auto inputs = plan.inputs;
	AppendAuthoredTextureCookRequests(Filesystem::GetEnginePath(), true, inputs, plan.observedBefore, requestSet);
	AppendAuthoredTextureCookRequests(plan.projectRoot, false, inputs, plan.observedBefore, requestSet);
	Cooking::RunCookRange(
		"Scene textures",
		scenes.size(),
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
			AddTextureCookRequest(requestSet, request);
		}
		inputs.merge(scene.inputs);
	}

	const auto requests = requestSet | std::views::values;
	return ShowcaseTextureRequests{{requests.begin(), requests.end()}, std::move(inputs)};
}
