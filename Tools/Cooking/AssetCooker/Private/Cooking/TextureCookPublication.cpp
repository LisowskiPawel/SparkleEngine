#include "Cooking/TextureCookPublication.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileSetCommit.h"
#include "Core/Public/Files/FileSetPublication.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Planning/CookDependencies.h"
#include "Planning/ShowcaseCookPlan.h"
#include "ToolConsole.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

class TextureCookScratch final
{
public:
	explicit TextureCookScratch(const std::filesystem::path& parent);
	~TextureCookScratch();

	TextureCookScratch(const TextureCookScratch&) = delete;
	TextureCookScratch& operator=(const TextureCookScratch&) = delete;

	std::filesystem::path root;
};

TextureCookScratch::TextureCookScratch(const std::filesystem::path& parent)
{
	std::filesystem::create_directories(parent);
	const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
	root = parent / ("textures-" + std::to_string(timestamp));
	if (!std::filesystem::create_directory(root))
	{
		throw Diagnostics::Error("Texture cook scratch directory already exists.");
	}
}

TextureCookScratch::~TextureCookScratch()
{
	std::error_code error;
	std::filesystem::remove_all(root, error);
}

static bool RunTextureCookWorker(const std::filesystem::path& executable, const std::filesystem::path& requestFile, const std::filesystem::path& projectRoot)
{
	const auto result = Process::RunChildProcess(
	    {.ExecutablePath = executable,
	        .Arguments = {"cook-request-file", Strings::ToNarrow(requestFile.wstring())},
	        .WorkingDirectory = projectRoot,
	        .OutputCallback = [](std::string_view output)
	        {
		        // The Windows text stream supplies line endings when forwarding the worker's text.
		        std::string text(output);
		        std::erase(text, '\r');
		        std::cout << text << std::flush;
	        }});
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

static std::vector<Files::FilePublication> PlanTextureReplacements(std::span<TextureCookRequest> stale, const std::filesystem::path& workerOutput)
{
	std::vector<Files::FilePublication> publication;
	publication.reserve(stale.size() + 2);
	for (auto& request : stale)
	{
		const auto stagedPath = workerOutput / (std::to_string(publication.size()) + ".stex");
		publication.push_back({stagedPath, std::exchange(request.outputPath, stagedPath)});
	}
	return publication;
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
	const TextureCookScratch scratch(cache.parent_path());
	const auto requestFile = scratch.root / "WorkerRequests.txt";
	std::vector<std::filesystem::path> roots{scratch.root, cache};
	std::vector<std::filesystem::path> inputs{requestFile};
	for (const auto& request : requests)
	{
		roots.push_back(request.outputPath.parent_path());
		inputs.push_back(request.sourcePath);
	}
	const auto stagedRequests = scratch.root / kTextureCookRequestsFile;
	const auto stagedDependencies = scratch.root / kTextureCookDependenciesFile;
	auto publication = PlanTextureReplacements(stale, scratch.root / "Prepared");
	publication.push_back({stagedRequests, cache / kTextureCookRequestsFile});
	publication.push_back({stagedDependencies, cache / kTextureCookDependenciesFile});

	Files::FileSetPublisher publisher(roots);
	publisher.Admit(publication, inputs);
	if (!stale.empty())
	{
		WriteTextureCookRequestList(requestFile, stale);
		if (!RunTextureCookWorker(executable, requestFile, plan.projectRoot))
		{
			return false;
		}
	}

	RequireTextureDependenciesCurrent(dependencies, previousDependencies, executable, plan.observedBefore);
	WriteTextureCookRequestList(stagedRequests, requests);
	RecordCookOutputs(dependencies, std::span(publication).first(publication.size() - 1));
	WriteCookDependencies(stagedDependencies, dependencies);

	const auto commit = Files::FileSetCommit::OpenFromEnvironment();
	publisher.Publish(commit.get());
	return true;
}
