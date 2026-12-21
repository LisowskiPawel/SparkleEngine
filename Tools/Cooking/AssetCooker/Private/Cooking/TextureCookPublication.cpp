#include "Cooking/TextureCookPublication.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Planning/CookDependencies.h"
#include "Planning/ShowcaseCookPlan.h"
#include "ToolConsole.h"
#include "ScratchDirectory.h"

#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

static bool RunTextureCookWorker(const std::filesystem::path& executable, const std::filesystem::path& requestFile, const std::filesystem::path& projectRoot, SparkleTools::ScratchDirectory& scratch)
{
	scratch.Settle(false);
	const auto result = Process::RunChildProcess(
		{
			.ExecutablePath = executable,
			.Arguments = {"cook-request-file", Strings::ToNarrow(requestFile.wstring())},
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
	if (result.Succeeded())
	{
		return true;
	}
	for (const auto line : std::views::split(std::string_view(result.CapturedOutput), '\n'))
	{
		if (std::string_view(line.begin(), line.end()).starts_with(ToolConsole::ErrorPrefix))
		{
			return false;
		}
	}
	if (!result.FailureReason.empty())
	{
		throw Diagnostics::Error(result.FailureReason);
	}
	throw Diagnostics::Error("TextureCooker exited with code " + std::to_string(result.ExitCode) + ".");
}

static void RequireTextureDependenciesCurrent(const CookDependencies& dependencies, const CookDependencies* previousDependencies, const std::filesystem::path& executable, std::uint64_t observedBefore)
{
	const bool bInputsCurrent = CookInputsCurrent(dependencies.inputs) && CookInputsCurrent(dependencies.textureSources);
	if (!bInputsCurrent || ObserveCookTools(executable, observedBefore) != dependencies.tools)
	{
		throw Diagnostics::Error("Texture cook dependencies changed before publication.");
	}

	if (previousDependencies)
	{
		for (const auto& product : dependencies.products)
		{
			if (!CookProductCurrent(product.first, *previousDependencies))
			{
				throw Diagnostics::Error("An accepted texture changed during cook admission: " + product.first.string());
			}
		}
	}
}

bool PrepareAndPublishTextures(
	const ShowcaseCookPlan& plan,
	const std::filesystem::path& cache,
	const std::filesystem::path& executable,
	const CookDependencies* previousDependencies,
	std::span<const TextureCookRequest> requests,
	std::span<TextureCookRequest> stale,
	CookDependencies& dependencies)
{
	SparkleTools::ScratchDirectory scratch(cache.parent_path(), "textures-");
	const auto requestFile = scratch.GetPath() / "WorkerRequests.txt";
	std::vector<std::filesystem::path> roots{scratch.GetPath(), cache};
	std::vector<std::filesystem::path> inputs{requestFile};
	for (const auto& request : requests)
	{
		roots.push_back(request.outputPath.parent_path());
		inputs.push_back(request.sourcePath);
	}
	Files::FileSetPublisher publisher(roots, inputs);
	const auto workerOutput = scratch.GetPath() / "Prepared";
	std::vector<Files::FilePublication> products;
	products.reserve(stale.size() + 1);
	for (auto& request : stale)
	{
		const auto stagedPath = workerOutput / (std::to_string(products.size()) + ".stex");
		const auto& replacement = products.emplace_back(publisher.ReservePreparedFile({stagedPath, request.outputPath}));
		request.outputPath = replacement.StagedPath;
	}
	const auto& requestsFile = products.emplace_back(publisher.StageFile(cache / kTextureCookRequestsFile));
	const auto dependenciesFile = publisher.StageFile(cache / kTextureCookDependenciesFile);
	if (!stale.empty())
	{
		WriteTextureCookRequestList(requestFile, stale);
		if (!RunTextureCookWorker(executable, requestFile, plan.projectRoot, scratch))
		{
			return false;
		}
	}

	ToolConsole::Progress("Finalizing textures...");
	RequireTextureDependenciesCurrent(dependencies, previousDependencies, executable, plan.observedBefore);
	WriteTextureCookRequestList(requestsFile.StagedPath, requests);
	RecordCookOutputs(dependencies, products);
	WriteCookDependencies(dependenciesFile.StagedPath, dependencies);

	publisher.Publish();
	return true;
}
