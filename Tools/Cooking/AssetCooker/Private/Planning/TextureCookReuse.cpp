#include "Planning/TextureCookReuse.h"

#include "Cooking/TextureCookPublication.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Planning/ShowcaseCookPlan.h"

#include <algorithm>
#include <set>
#include <utility>

std::optional<AcceptedTextureRequests> ReadAcceptedTextureRequests(const std::filesystem::path& cache)
{
	try
	{
		const Files::FileSetReadScope accepted(cache);
		auto dependencies = ReadCookDependencies(cache / kTextureCookDependenciesFile);
		const auto requestPath = cache / kTextureCookRequestsFile;
		if (dependencies && CookProductCurrent(requestPath, *dependencies))
		{
			auto requests = LoadTextureCookRequestList(requestPath);
			if (CookProductCurrent(requestPath, *dependencies))
			{
				return AcceptedTextureRequests{std::move(*dependencies), std::move(requests)};
			}
		}
	}
	catch (const Diagnostics::Error&)
	{
		// No reusable request list is available.
	}
	return std::nullopt;
}

static bool TextureProductCurrent(const std::filesystem::path& path, const CookDependencies& dependencies)
{
	try
	{
		const Files::FileSetReadScope accepted(path.parent_path());
		return CookProductCurrent(path, dependencies);
	}
	catch (const Diagnostics::Error&)
	{
		return false;
	}
}

static bool ReuseTextureProduct(
    const AcceptedTextureRequests& accepted,
    const TextureCookRequest& request,
    const std::filesystem::path& output,
    const std::filesystem::path& source,
    const CookFileState& state,
    CookFiles& products)
{
	const auto previousRequest = std::ranges::lower_bound(accepted.requests, request.assetId, {}, &TextureCookRequest::assetId);
	const bool bSameRequest = previousRequest != accepted.requests.end() && *previousRequest == request;
	if (!bSameRequest)
	{
		return false;
	}

	const auto previousSource = accepted.dependencies.textureSources.find(source);
	const bool bSameSource = previousSource != accepted.dependencies.textureSources.end() && previousSource->second == state;
	if (!bSameSource || !TextureProductCurrent(output, accepted.dependencies))
	{
		return false;
	}

	products.emplace(output, accepted.dependencies.products.at(output));
	return true;
}

std::vector<TextureCookRequest> FindStaleTextures(std::span<const TextureCookRequest> requests, const AcceptedTextureRequests* accepted, std::uint64_t observedBefore, CookDependencies& dependencies)
{
	std::vector<std::filesystem::path> sources;
	sources.reserve(requests.size());
	for (const auto& request : requests)
	{
		sources.push_back(request.sourcePath);
	}
	dependencies.textureSources = ObserveCookFiles(sources, observedBefore);

	const auto& textureRoot = Filesystem::GetCookedTextureRootPath();
	std::set<std::wstring> outputs;
	std::vector<TextureCookRequest> stale;
	for (const auto& request : requests)
	{
		const auto output = Paths::Normalize(request.outputPath);
		const bool bInsideTextureRoot = Paths::IsUnderRoot(output, textureRoot);
		const bool bDistinctOutput = bInsideTextureRoot && outputs.insert(Paths::MakePathKey(output)).second;
		if (!bDistinctOutput)
		{
			throw Diagnostics::Error("Texture requests must have distinct destinations under the cooked texture root.");
		}

		const auto source = CookDependencyPath(request.sourcePath);
		const auto& state = dependencies.textureSources.at(source);
		if (!state.changed)
		{
			throw Diagnostics::Error("Texture source does not exist: " + source.string());
		}
		if (!accepted || !ReuseTextureProduct(*accepted, request, output, source, state, dependencies.products))
		{
			stale.push_back(request);
		}
	}
	return stale;
}

bool CanReuseTextureRequests(const ShowcaseCookPlan& plan, const CookDependencies& dependencies)
{
	return CookInputsCurrent(dependencies.inputs) && std::ranges::all_of(plan.inputs, [&](const auto& input) { return dependencies.inputs.contains(input.first); })
	    && std::ranges::all_of(plan.sceneEntries, [&](const auto& scene) { return dependencies.inputs.contains(CookDependencyPath(scene.sourcePath)); });
}
