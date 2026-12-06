#include "PCH.h"

#include "Cooking/CookTextureRequestFile.h"

#include "Constants/TextureCookerConstants.h"
#include "Cooking/TextureCookBatchExecutor.h"
#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Files/FileSetPublication.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolConsole.h"
#include "ToolWorkProgressWriter.h"

#include <iostream>
#include <exception>
#include <initializer_list>
#include <optional>
#include <span>
#include <system_error>
#include <utility>
#include <vector>

static std::vector<Files::FilePublication> BuildPublication(const std::vector<TextureCookRequest>& requests)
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
	for (const auto* root : {&Filesystem::GetProjectPath(), &Filesystem::GetEnginePath()})
	{
		const auto assets = *root / "Assets";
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

static std::vector<std::filesystem::path> CollectProtectedInputs(const std::vector<TextureCookRequest>& requests, const std::filesystem::path& requestFilePath)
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

	constexpr std::size_t textureCookMemoryBudget = 1024ull * 1024ull * 1024ull;
	const std::size_t totalWork = requests.size() + 1;
	ToolWorkProgressWriter progress(std::cout);
	progress.Report("Cooking textures", 0, totalWork);

	try
	{
		const auto publication = BuildPublication(requests);
		const auto inputs = CollectProtectedInputs(requests, requestFilePath);
		std::vector<std::filesystem::path> roots;
		for (const auto& request : requests)
		{
			const auto root = std::filesystem::absolute(request.outputPath).parent_path();
			roots.push_back(root);
		}
		Files::FileSetPublisher publisher(roots);
		publisher.Admit(publication, inputs);

		const auto sources = std::span(inputs).subspan(1);
		TextureCookBatchExecutor executor(requests, sources, publication, textureCookMemoryBudget, progress);
		if (!executor.Execute())
		{
			return TextureCookerConstants::ExitCookFailed;
		}

		progress.Report("Publishing cooked textures", requests.size(), totalWork);

		publisher.Publish();
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return TextureCookerConstants::ExitCookFailed;
	}

	progress.Report("Cooked textures published", totalWork, totalWork);
	return TextureCookerConstants::ExitSuccess;
}
