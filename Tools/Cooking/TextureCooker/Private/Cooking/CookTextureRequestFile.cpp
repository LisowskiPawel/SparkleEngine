#include "Cooking/CookTextureRequestFile.h"

#include "Cooking/CookedTextureAssetWriter.h"
#include "Cooking/TextureCookMemoryLimiter.h"
#include "CookTaskRange.h"
#include "Processing/TextureProcessor.h"
#include "SourceLoading/TextureSource.h"
#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolConsole.h"

#include <exception>
#include <span>
#include <utility>
#include <vector>

static void CookTextureProducts(std::span<const TextureCookRequest> requests, const std::filesystem::path& preparedDirectory)
{
	if (!std::filesystem::create_directory(preparedDirectory))
	{
		throw Diagnostics::Error("Texture worker requires a new prepared directory.");
	}

	constexpr std::size_t processingMemoryBudget = 1024ull * 1024ull * 1024ull;
	TextureCookMemoryLimiter processingMemory(processingMemoryBudget);
	Cooking::RunCookRange(
	    "Textures prepared",
	    requests.size(),
	    [&](std::size_t index)
	    {
		    const auto& request = requests[index];
		    if (!request.sourcePath.is_absolute())
		    {
			    throw Diagnostics::Error("Texture worker requires an absolute source path.");
		    }
		    const auto resolved = Paths::Normalize(request.sourcePath);
		    auto source = LoadTextureSource(request.sourcePath, resolved, request.policy, processingMemory);
		    auto texture = ProcessTexture(request.policy, std::move(source.Images));
		    const auto stagedPath = PreparedTexturePath(preparedDirectory, request.assetId);
		    StageCookedTextureAsset(texture, request.policy.mipPolicy, stagedPath);
	    },
	    [&](std::size_t index) -> const std::filesystem::path& { return requests[index].sourcePath; });
}

TextureCookResult CookTextureRequestFile(const std::filesystem::path& requestFilePath, const std::filesystem::path& preparedDirectory)
{
	std::vector<TextureCookRequest> requests;
	try
	{
		requests = LoadTextureCookRequestList(requestFilePath);
	}
	catch (const Diagnostics::Error& error)
	{
		ToolConsole::Error(error.what());
		return TextureCookResult::RequestReadFailed;
	}

	try
	{
		CookTextureProducts(requests, preparedDirectory);
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return TextureCookResult::CookFailed;
	}

	return TextureCookResult::Success;
}
