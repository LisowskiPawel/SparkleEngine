#include "Cooking/CookTextureRequestFile.h"

#include "Constants/TextureCookerConstants.h"
#include "Cooking/TextureAssetCooker.h"
#include "Cooking/TextureCookMemoryLimiter.h"
#include "CookTaskRange.h"
#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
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
	const auto inputs = CollectProtectedInputs(requests, requestFilePath);
	std::vector<std::filesystem::path> roots;
	roots.reserve(requests.size());
	for (const auto& request : requests)
	{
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
		Cooking::CookWorkerCount(),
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
