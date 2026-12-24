#include "PCH.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Textures/TextureCache.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Paths/PathUtils.h"
#include "RHI/Public/Commands/RenderCommandList.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_textureCacheLogger, "Renderer.TextureCache");

void TextureCache::UploadReadyTextures(RenderCommandList& commandList, std::vector<RhiResourceHandle>& uploadedResources)
{
	for (TextureRequest& request : m_requests)
	{
		const bool bHasPayload = request.bWanted && request.Decoded;
		if (!bHasPayload || !m_residency.BeginUpload(request.Residency))
		{
			continue;
		}

		request.Uploaded = m_textureFactory.Create(request.Source.Path, *request.Decoded, commandList);

		request.Decoded.reset();
		const RhiResourceHandle resource = m_resourceService.GetResourceHandle(request.Uploaded->Resource);
		uploadedResources.push_back(resource);
	}
}

void TextureCache::ActivateResidentRequests() noexcept
{
	for (TextureRequest& request : m_requests)
	{
		if (!request.Uploaded)
		{
			continue;
		}

		m_residency.SettleUpload(request.Residency, m_submissions);
		if (request.Residency.State == AssetResidencyState::Retired)
		{
			m_textureFactory.Release(*request.Uploaded);
			request.Uploaded.reset();
			continue;
		}
		if (request.Residency.State != AssetResidencyState::Resident)
		{
			continue;
		}

		const ActiveTexture active{.Texture = *request.Uploaded, .SceneGeneration = request.SceneGeneration};
		if (!m_pathTextures.try_emplace(request.Source.CacheKey, active).second)
		{
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "A scene texture path was activated twice.");
		}
		++m_bindingRevision;
		request.Uploaded.reset();
	}

	std::erase_if(
		m_requests,
		[](const TextureRequest& request) noexcept
		{
			const auto state = request.Residency.State;
			const bool bTerminal = state == AssetResidencyState::Resident || state == AssetResidencyState::Retired;
			return bTerminal && !request.Load && !request.Decoded && !request.Uploaded;
		});
}

void TextureCache::QueueTextureRetirement(ActiveTexture texture, std::uint64_t bindingRevision)
{
	m_retiredTextures.push_back(RetiredTexture{.BindingRevision = bindingRevision, .Active = texture});
}

const RendererTexture* TextureCache::FindPathTexture(const TextureKey& key) const noexcept
{
	const auto defaultTexture = m_defaultTextures.find(key);
	if (defaultTexture != m_defaultTextures.end())
	{
		return &defaultTexture->second;
	}

	const auto texture = m_pathTextures.find(key);
	return texture != m_pathTextures.end() ? &texture->second.Texture : nullptr;
}

const TextureCache::TextureRequest* TextureCache::FindRequest(const TextureKey& key, std::uint32_t generation) const noexcept
{
	const auto match = std::ranges::find_if(m_requests,
	                                        [&](const TextureRequest& request)
	                                        {
		                                        return request.bWanted && request.SceneGeneration == generation && request.Source.CacheKey == key;
	                                        });
	return match != m_requests.end() ? &*match : nullptr;
}

std::optional<TextureCache::ResolvedTexturePath> TextureCache::ResolveTexturePath(const std::filesystem::path& texturePath) const noexcept
{
	const auto resolvedPath = Filesystem::ResolveCookedTexturePath(texturePath);
	if (!resolvedPath)
	{
		return std::nullopt;
	}
	TextureKey cacheKey = Paths::MakePathKey(*resolvedPath);
	if (cacheKey.empty())
	{
		return std::nullopt;
	}
	return ResolvedTexturePath{.Path = *resolvedPath, .CacheKey = std::move(cacheKey)};
}
