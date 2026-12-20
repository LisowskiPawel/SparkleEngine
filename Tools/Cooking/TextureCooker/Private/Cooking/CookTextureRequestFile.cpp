#include "Cooking/CookTextureRequestFile.h"

#include "Constants/TextureCookerConstants.h"
#include "Cooking/TextureAssetCooker.h"
#include "Cooking/TextureCookMemoryLimiter.h"
#include "CookTaskRange.h"
#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolConsole.h"

#include <exception>
#include <span>
#include <system_error>
#include <vector>

static void CookTextureProducts(std::span<const TextureCookRequest> requests, const std::filesystem::path& requestFilePath)
{
	std::vector<std::filesystem::path> inputs{requestFilePath};
	std::vector<std::filesystem::path> roots;
	inputs.reserve(requests.size() + 1);
	roots.reserve(requests.size());
	for (const auto& request : requests)
	{
		std::error_code error;
		const bool bSourceFile = request.sourcePath.is_absolute() && std::filesystem::is_regular_file(request.sourcePath, error);
		if (!bSourceFile)
		{
			throw Diagnostics::Error("Texture worker requires an existing absolute source file: '" + Strings::ToNarrow(request.sourcePath.wstring()) + "'.");
		}
		inputs.push_back(Paths::Normalize(request.sourcePath));
		roots.push_back(std::filesystem::absolute(request.outputPath).parent_path());
	}

	Files::FileSetPublisher publisher(roots, inputs);
	std::vector<std::filesystem::path> stagedPaths;
	stagedPaths.reserve(requests.size());
	for (const auto& request : requests)
	{
		stagedPaths.push_back(publisher.StageFile(request.outputPath).StagedPath);
	}

	constexpr std::size_t processingMemoryBudget = 1024ull * 1024ull * 1024ull;
	TextureCookMemoryLimiter processingMemory(processingMemoryBudget);
	const auto sources = std::span(inputs).subspan(1);
	Cooking::RunCookRange(
	    "Textures prepared",
	    requests.size(),
	    [&](std::size_t index) { CookTextureAsset(requests[index], sources[index], stagedPaths[index], processingMemory); },
	    [&](std::size_t index) -> const std::filesystem::path& { return requests[index].sourcePath; });
	publisher.Publish();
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
