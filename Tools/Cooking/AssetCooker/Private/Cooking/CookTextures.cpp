// Cooks the textures of one cook run, reusing every texture whose inputs are unchanged.

#include "Cooking/AssetCookStages.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "Core/Public/Files/StagedFileSet.h"
#include "Cooking/BuildTextureCookRequests.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolSupport/Public/ScratchDirectory.h"
#include "ToolSupport/Public/ToolConsole.h"

#include <algorithm>
#include <format>
#include <iostream>
#include <set>
#include <utility>

static constexpr char kRequestsFile[] = "Requests.json";
static constexpr char kDependenciesFile[] = "Dependencies.json";

struct AcceptedTextures final
{
	CookDependencies dependencies;
	std::vector<TextureCookRequest> requests;
};

static std::optional<AcceptedTextures> ReadAcceptedTextures(const std::filesystem::path& cache, const CookFiles& tools)
{
	try
	{
		const Files::DirectoryReadLock accepted(cache);
		auto dependencies = ReadCookDependencies(cache / kDependenciesFile);
		const auto requestPath = cache / kRequestsFile;
		const bool bSameTools = dependencies && dependencies->tools == tools;
		if (bSameTools && CookProductCurrent(requestPath, *dependencies))
		{
			return AcceptedTextures{std::move(*dependencies), LoadTextureCookRequestList(requestPath)};
		}
	}
	catch (const Diagnostics::Error&)
	{
		// A missing or busy accepted set cannot be reused.
	}
	return std::nullopt;
}

static bool CanReuseRequests(const ShowcaseCookPlan& plan, const CookFiles& inputs)
{
	return CookInputsCurrent(inputs) && std::ranges::all_of(plan.inputs, [&](const auto& input) { return inputs.contains(input.first); })
		&& std::ranges::all_of(plan.sceneEntries, [&](const auto& scene) { return inputs.contains(CookDependencyPath(scene.sourcePath)); });
}

static bool CanReuseProduct(const AcceptedTextures& accepted, const TextureCookRequest& request, const std::filesystem::path& output, const CookFiles::value_type& source)
{
	const auto previousRequest = std::ranges::lower_bound(accepted.requests, request.outputPath, {}, &TextureCookRequest::outputPath);
	const bool bSameRequest = previousRequest != accepted.requests.end() && *previousRequest == request;
	const auto previousSource = accepted.dependencies.textureSources.find(source.first);
	const bool bSameSource = previousSource != accepted.dependencies.textureSources.end() && previousSource->second == source.second;
	if (!bSameRequest || !bSameSource)
	{
		return false;
	}
	try
	{
		const Files::DirectoryReadLock committed(output.parent_path());
		return CookProductCurrent(output, accepted.dependencies);
	}
	catch (const Diagnostics::Error&)
	{
		return false;
	}
}

static std::vector<TextureCookRequest> FindStaleTextures(
	std::span<const TextureCookRequest> requests,
	const std::optional<AcceptedTextures>& accepted,
	std::int64_t observedBefore,
	CookDependencies& dependencies)
{
	const auto& textureRoot = Filesystem::GetCookedTextureRootPath();
	std::set<std::wstring> outputs;
	std::vector<TextureCookRequest> stale;
	for (const auto& request : requests)
	{
		const auto output = Paths::Normalize(request.outputPath);
		const bool bDistinctOutput = outputs.insert(Paths::MakePathKey(output)).second;
		if (!bDistinctOutput || !Paths::IsUnderRoot(output, textureRoot))
		{
			throw Diagnostics::Error("Texture requests must have distinct destinations under the cooked texture root.");
		}

		const auto& source = RecordTextureSource(dependencies.textureSources, request.sourcePath, observedBefore);
		if (accepted && CanReuseProduct(*accepted, request, output, source))
		{
			dependencies.products.emplace(output, accepted->dependencies.products.at(output));
		}
		else
		{
			stale.push_back(request);
		}
	}
	return stale;
}

static void RunTextureCooker(const std::filesystem::path& executable, const std::filesystem::path& requestFile, const std::filesystem::path& projectRoot, SparkleTools::ScratchDirectory& scratch)
{
	scratch.Settle(false);
	const auto result = Process::RunChildProcess(
		{
			.ExecutablePath = executable,
			.Arguments = {Strings::ToNarrow(requestFile.native())},
			.WorkingDirectory = projectRoot,
			.OutputCallback = [](std::string_view output)
			{
				// The Windows text stream supplies line endings when forwarding the worker's text.
				std::string text(output);
				std::erase(text, '\r');
				std::cout << text << std::flush;
			}
		});
	scratch.Settle(result.bTreeSettled);
	if (!result.Succeeded())
	{
		throw Diagnostics::Error(result.FailureReason.empty() ? std::format("TextureCooker exited with code {}.", result.ExitCode) : result.FailureReason);
	}
}

static void RequireCurrent(const CookDependencies& dependencies, const std::optional<AcceptedTextures>& accepted, const std::filesystem::path& worker, std::int64_t observedBefore)
{
	const bool bInputsCurrent = CookInputsCurrent(dependencies.inputs) && CookInputsCurrent(dependencies.textureSources);
	if (!bInputsCurrent || ObserveCookTools(worker, observedBefore) != dependencies.tools)
	{
		throw Diagnostics::Error("Texture cook dependencies changed before commit.");
	}
	for (const auto& product : dependencies.products)
	{
		if (!CookProductCurrent(product.first, accepted->dependencies))
		{
			throw Diagnostics::Error("An accepted texture changed during cook admission: " + product.first.string());
		}
	}
}

static void CookAndCommit(
	const ShowcaseCookPlan& plan,
	const std::filesystem::path& cache,
	const std::filesystem::path& worker,
	const std::optional<AcceptedTextures>& accepted,
	const std::vector<TextureCookRequest>& requests,
	std::vector<TextureCookRequest> stale,
	CookDependencies& dependencies)
{
	SparkleTools::ScratchDirectory scratch(cache.parent_path(), "textures-");
	const auto workerRequests = scratch.GetPath() / "WorkerRequests.json";
	std::vector<std::filesystem::path> roots{scratch.GetPath(), cache};
	std::vector<std::filesystem::path> inputs{workerRequests};
	for (const auto& request : requests)
	{
		roots.push_back(request.outputPath.parent_path());
		inputs.push_back(request.sourcePath);
	}
	Files::StagedFileSet files(roots, inputs);
	for (std::size_t index = 0; index < stale.size(); ++index)
	{
		auto& output = stale[index].outputPath;
		output = files.AddStagedFile({scratch.GetPath() / std::format("{}.stex", index), output}).StagedPath;
	}
	const auto requestsFile = files.StageFile(cache / kRequestsFile);
	const auto productCount = files.GetFileCount();
	const auto dependenciesFile = files.StageFile(cache / kDependenciesFile);
	if (!stale.empty())
	{
		WriteTextureCookRequestList(workerRequests, stale);
		RunTextureCooker(worker, workerRequests, plan.projectRoot, scratch);
	}

	ToolConsole::Progress("Finalizing textures...");
	RequireCurrent(dependencies, accepted, worker, plan.observedBefore);
	WriteTextureCookRequestList(requestsFile.StagedPath, requests);
	RecordCookOutputs(dependencies, files, 0, productCount);
	WriteCookDependencies(dependenciesFile.StagedPath, dependencies);
	files.Commit();
}

void CookTextures(const ShowcaseCookPlan& plan, const std::filesystem::path& scratch, const std::filesystem::path& worker)
{
	const auto cache = scratch / "Textures";
	CookDependencies dependencies{.tools = ObserveCookTools(worker, plan.observedBefore)};
	const auto accepted = ReadAcceptedTextures(cache, dependencies.tools);
	const bool bReuseRequests = accepted && CanReuseRequests(plan, accepted->dependencies.inputs);
	auto [requests, inputs] = bReuseRequests ? ShowcaseTextureRequests{accepted->requests, accepted->dependencies.inputs} : BuildTextureCookRequests(plan);
	dependencies.inputs = std::move(inputs);
	auto stale = FindStaleTextures(requests, accepted, plan.observedBefore, dependencies);
	ToolConsole::Progress(std::format("Textures to cook: {} of {} requested.", stale.size(), requests.size()));
	if (!bReuseRequests || !stale.empty())
	{
		CookAndCommit(plan, cache, worker, accepted, requests, std::move(stale), dependencies);
	}
}
