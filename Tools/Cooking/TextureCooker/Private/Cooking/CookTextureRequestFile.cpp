#include "Cooking/CookTextureRequestFile.h"

#include "Cooking/CookedTextureAssetWriter.h"
#include "Cooking/TextureCookMemoryLimiter.h"
#include "CookTaskRange.h"
#include "Processing/TextureProcessor.h"
#include "SourceLoading/TextureSource.h"
#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"

#include <utility>

void CookTextureRequestFile(const std::filesystem::path& requestFilePath, const std::filesystem::path& preparedDirectory)
{
	const auto requests = LoadTextureCookRequestList(requestFilePath);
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
			auto source = LoadTextureSource(request.sourcePath, request.policy, processingMemory);
			auto texture = ProcessTexture(request.policy, std::move(source.Images));
			const auto stagedPath = PreparedTexturePath(preparedDirectory, request.assetId);
			StageCookedTextureAsset(texture, request.policy.mipPolicy, stagedPath);
		},
		[&](std::size_t index) -> const std::filesystem::path& { return requests[index].sourcePath; });
}
