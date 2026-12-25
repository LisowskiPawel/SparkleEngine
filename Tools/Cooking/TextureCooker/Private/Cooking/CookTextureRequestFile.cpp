#include "Cooking/CookTextureRequestFile.h"

#include "Cooking/CookedTextureAssetWriter.h"
#include "CookTaskRange/Public/CookTaskRange.h"
#include "Processing/TextureProcessor.h"
#include "SourceLoading/TextureSource.h"
#include "TextureCooker/Public/TextureCookRequestList.h"

void CookTextureRequestFile(const std::filesystem::path& requestFilePath)
{
	const auto requests = LoadTextureCookRequestList(requestFilePath);
	Cooking::RunCookRange(
		"Textures",
		requests.size(),
		[&](std::size_t index)
		{
			const auto& request = requests[index];
			auto source = LoadTextureSource(request.sourcePath, request.policy);
			const auto texture = ProcessTexture(request.policy, std::move(source));
			StageCookedTextureAsset(texture, request.policy.mipPolicy, request.outputPath);
		},
		[&](std::size_t index) -> const std::filesystem::path& { return requests[index].sourcePath; });
}
