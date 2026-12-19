#include "Cooking/CookTextureRequestFile.h"

#include "Constants/TextureCookerConstants.h"
#include "Cooking/TextureAssetCooker.h"
#include "Cooking/TextureCookMemoryLimiter.h"
#include "CookTaskRange.h"
#include "SourceLoading/TextureSource.h"
#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolConsole.h"

#include <exception>
#include <optional>
#include <span>
#include <system_error>
#include <utility>
#include <vector>

static std::vector<Files::FilePublication> BuildPublication(std::span<const TextureCookRequest> requests)
{
	std::vector<Files::FilePublication> publication;
	publication.reserve(requests.size());
	for (const auto& request : requests)
	{
		publication.push_back({Files::BuildTemporaryPath(request.outputPath, ".cook-generation"), request.outputPath});
	}
	return publication;
}

static std::optional<std::filesystem::path> FindTextureFile(const std::filesystem::path& path)
{
	std::error_code error;
	if (std::filesystem::is_regular_file(path, error))
	{
		return Paths::Normalize(path);
	}
	return std::nullopt;
}

static std::optional<std::filesystem::path> ResolveSourceTexture(const std::filesystem::path& path)
{
	if (path.empty())
	{
		return std::nullopt;
	}
	if (path.is_absolute())
	{
		return FindTextureFile(path);
	}
	const std::filesystem::path roots[]{Filesystem::GetProjectPath(), Filesystem::GetEnginePath()};
	for (const auto& root : roots)
	{
		const auto assets = root / "Assets";
		if (auto texture = FindTextureFile(assets / "Textures" / path))
		{
			return texture;
		}
		if (auto texture = FindTextureFile(assets / path))
		{
			return texture;
		}
	}
	return std::nullopt;
}

static std::vector<std::filesystem::path> CollectProtectedInputs(std::span<const TextureCookRequest> requests, const std::filesystem::path& requestFilePath)
{
	std::vector<std::filesystem::path> inputs{requestFilePath};
	inputs.reserve(requests.size() + 1);
	for (const auto& request : requests)
	{
		auto source = ResolveSourceTexture(request.sourcePath);
		if (!source)
		{
			throw Diagnostics::Error("Unable to resolve source texture '" + Strings::ToNarrow(request.sourcePath.wstring()) + "'.");
		}
		inputs.push_back(std::move(*source));
	}
	return inputs;
}

static void CookTextureProducts(std::span<const TextureCookRequest> requests, const std::filesystem::path& requestFilePath)
{
	const auto publication = BuildPublication(requests);
	const auto inputs = CollectProtectedInputs(requests, requestFilePath);
	std::vector<std::filesystem::path> roots;
	for (const auto& file : publication)
	{
		roots.push_back(std::filesystem::absolute(file.PublishedPath).parent_path());
	}

	Files::FileSetPublisher publisher(roots);
	publisher.Admit(publication, inputs);
	constexpr std::size_t processingMemoryBudget = 1024ull * 1024ull * 1024ull;
	const auto workers = Cooking::CookWorkerCount();
	TextureCookMemoryLimiter processingMemory(processingMemoryBudget);
	TextureCookMemoryLimiter sourceMemory(2 * MaximumTextureSourceBytes * workers);
	const auto sources = std::span(inputs).subspan(1);
	try
	{
		Cooking::RunCookRange(
		    "Textures prepared",
		    requests.size(),
		    workers,
		    [&](std::size_t index)
		    {
			    const auto& stagedPath = publication[index].StagedPath;
			    Files::CleanupTemporaryFile(stagedPath);
			    CookTextureAsset(requests[index], sources[index], stagedPath, processingMemory, sourceMemory);
		    },
		    [&](std::size_t index) -> const std::filesystem::path& { return requests[index].sourcePath; });
		publisher.Publish();
	}
	catch (...)
	{
		for (const auto& file : publication)
		{
			Files::CleanupTemporaryFile(file.StagedPath);
		}
		throw;
	}
}

int CookTextureRequestFile(const std::filesystem::path& requestFilePath)
{
	std::vector<TextureCookRequest> requests;
	try
	{
		requests = LoadTextureCookRequestList(requestFilePath);
	}
	catch (const Diagnostics::Error& error)
	{
		ToolConsole::Error(error.what());
		return TextureCookerConstants::ExitLoadRequestFileFailed;
	}

	try
	{
		CookTextureProducts(requests, requestFilePath);
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return TextureCookerConstants::ExitCookFailed;
	}

	return TextureCookerConstants::ExitSuccess;
}
