#include "Cooking/AssetCookStages.h"

#include "Cooking/BuildTextureCookRequests.h"
#include "Cooking/TextureCookPublication.h"
#include "Planning/TextureCookReuse.h"
#include "ToolConsole.h"

#include <format>
#include <utility>

bool CookTextures(const ShowcaseCookPlan& plan, const std::filesystem::path& scratch, const std::filesystem::path& worker)
{
	const auto cache = scratch / "Textures";
	const auto accepted = ReadAcceptedTextureRequests(cache);
	CookDependencies dependencies{.tools = ObserveCookTools(worker, plan.observedBefore)};
	const auto* reusable = accepted && accepted->dependencies.tools == dependencies.tools ? &*accepted : nullptr;
	const bool bReuseRequests = reusable && CanReuseTextureRequests(plan, reusable->dependencies);
	auto discovered = bReuseRequests ? ShowcaseTextureRequests{} : BuildTextureCookRequests(plan);
	dependencies.inputs = bReuseRequests ? reusable->dependencies.inputs : std::move(discovered.inputs);
	const auto& requests = bReuseRequests ? reusable->requests : discovered.requests;
	auto stale = FindStaleTextures(requests, reusable, plan.observedBefore, dependencies);
	ToolConsole::Progress(std::format("Textures to cook: {} of {} requested.", stale.size(), requests.size()));
	if (bReuseRequests && stale.empty())
	{
		return true;
	}

	const auto* previousDependencies = reusable ? &reusable->dependencies : nullptr;
	return PrepareAndPublishTextures(plan, cache, worker, previousDependencies, requests, stale, dependencies);
}
