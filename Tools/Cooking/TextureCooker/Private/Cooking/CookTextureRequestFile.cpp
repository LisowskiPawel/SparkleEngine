#include "Cooking/CookTextureRequestFile.h"

#include "Cooking/CookedTextureAssetWriter.h"
#include "Cooking/TextureCookMemoryLimiter.h"
#include "CookTaskRange.h"
#include "Processing/TextureProcessor.h"
#include "SourceLoading/TextureSource.h"
#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolConsole.h"

#include <exception>
#include <span>
#include <system_error>
#include <utility>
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
		[&](std::size_t index)
		{
			const auto& request = requests[index];
			auto source = LoadTextureSource(request.sourcePath, sources[index], request.policy, processingMemory);
			auto texture = ProcessTexture(request.policy, std::move(source.Images));
			StageCookedTextureAsset(texture, request.policy.mipPolicy, stagedPaths[index]);
		},
		[&](std::size_t index) -> const std::filesystem::path& { return requests[index].sourcePath; });
	publisher.Publish();
}

TextureCookResult CookTextureRequestFile(const std::filesystem::path& requestFilePath)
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
		CookTextureProducts(requests, requestFilePath);
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return TextureCookResult::CookFailed;
	}

	return TextureCookResult::Success;
}
