#include "PCH.h"

#include "Cooking/TextureAssetCooker.h"
#include "Cooking/CookedTextureAssetWriter.h"
#include "Cooking/TextureCookMemoryLimiter.h"
#include "Processing/TextureProcessor.h"
#include "SourceLoading/TextureSource.h"
#include "TextureCookRequestList.h"

void CookTextureAsset(
    const TextureCookRequest& request,
    const std::filesystem::path& resolvedSourcePath,
    const std::filesystem::path& stagedOutputPath,
    TextureCookMemoryLimiter& memoryLimiter,
    TextureCookMemoryLimiter& sourceMemory)
{
	auto sourceLease = sourceMemory.Acquire(2 * MaximumTextureSourceBytes);
	TextureSource source = LoadTextureSource(request.sourcePath, resolvedSourcePath, request.policy, memoryLimiter);
	auto cookedTexture = ProcessTexture(request.policy, std::move(source.Images));

	StageCookedTextureAsset(cookedTexture, request.policy.mipPolicy, stagedOutputPath);
}
