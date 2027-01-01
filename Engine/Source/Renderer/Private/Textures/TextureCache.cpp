// Keeps the textures the scene uses resident on the GPU, within budget and without stalling the frame.

#include "PCH.h"
#include "Textures/TextureCache.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Paths/PathUtils.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Resources/RhiResourceAllocator.h"
#include "Textures/CookedTextureDecoding.h"

#include <format>
#include <optional>
#include <string>
#include <system_error>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_textureCacheLogger, "Renderer.TextureCache");

// One scene texture on its way from its cooked file to the GPU.
class TextureCache::SceneTextureRequest final : public StreamedAsset
{
public:
	SceneTextureRequest(TextureCache& cache, ResolvedTexturePath source, std::uint64_t reservedBytes) :
		StreamedAsset(reservedBytes),
		m_cache(cache),
		m_source(std::move(source))
	{
	}

	~SceneTextureRequest() noexcept override { ReleaseGpuTexture(m_cache.m_dynamicRhi, m_uploaded); }

private:
	bool HasSourceFile() const noexcept override { return true; }

	void ReadSource() override
	{
		const auto reservedBytes = GetReservedBytes();
		m_file = ReadCookedTextureFile(m_source.Path, reservedBytes);
	}

	void Prepare() override { m_decoded = DecodeCookedTexture(m_source.Path, std::move(m_file)); }

	std::uint64_t GetUploadBytes() const noexcept override
	{
		const std::uint64_t uploadBytes = m_decoded.GetPayload().size();
		return uploadBytes;
	}

	void Upload(RhiCommandList& commandList) override
	{
		m_uploaded = CreateGpuTexture(m_cache.m_dynamicRhi, commandList, m_source.Path, m_decoded);
		m_decoded = {};

		const RhiResourceHandle resource = m_cache.m_dynamicRhi.GetResourceAllocator().GetResourceHandle(m_uploaded.Resource);
		m_cache.m_frameUploads.push_back(resource);
	}

	void Activate() override
	{
		const bool bTryEmplace = static_cast<bool>(m_cache.m_pathTextures.try_emplace(m_source.CacheKey, m_uploaded).second);
		if (!bTryEmplace)
		{
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "A scene texture path was activated twice.");
		}

		m_uploaded = {};
		m_cache.m_pendingTextures.erase(m_source.CacheKey);
		++m_cache.m_bindingRevision;
	}

	std::string Describe() const override
	{
		auto text = std::format("Texture '{}'", m_source.Path.string());
		return text;
	}

	TextureCache& m_cache;
	ResolvedTexturePath m_source;
	std::vector<std::uint8_t> m_file;
	RhiTextureUploadDesc m_decoded;
	GpuTexture m_uploaded;
};

TextureCache::TextureCache(DynamicRhi& dynamicRhi, const RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks) :
	m_dynamicRhi(dynamicRhi),
	m_streaming(tasks, commandListExecutor, AssetStreamingBudget{.MaximumPendingUploadBytes = 512ull * 1024ull * 1024ull})
{
}

TextureCache::~TextureCache() noexcept
{
	for (GpuTexture& texture : m_defaultTextures)
	{
		ReleaseGpuTexture(m_dynamicRhi, texture);
	}

	for (auto& [key, texture] : m_pathTextures)
	{
		ReleaseGpuTexture(m_dynamicRhi, texture);
	}
}

TextureCache::ResolvedTexturePath TextureCache::ResolveTexturePath(const std::filesystem::path& texturePath)
{
	const std::optional<std::filesystem::path> resolvedPath = Filesystem::ResolveCookedTexturePath(texturePath);
	TextureKey cacheKey = resolvedPath ? Paths::MakePathKey(*resolvedPath) : TextureKey{};
	const bool bCacheKeyEmpty = cacheKey.empty();
	if (bCacheKeyEmpty)
	{
		const auto texturePathText = texturePath.string();
		const std::string message = std::format("Cooked texture '{}' could not be resolved.", texturePathText);
		Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
	}

	TextureCache::ResolvedTexturePath resolvedTexturePath = {.Path = *resolvedPath, .CacheKey = std::move(cacheKey)};
	return resolvedTexturePath;
}

void TextureCache::LoadDefaultTextures(RhiCommandList& commandList)
{
	const bool bDefaultsLoaded = static_cast<bool>(m_defaultTextures.back());
	if (bDefaultsLoaded)
	{
		return;
	}

	for (std::size_t index = 0; index < m_defaultTextures.size(); ++index)
	{
		const std::filesystem::path path = ResolveTexturePath(DefaultTexturePaths[index]).Path;
		try
		{
			std::vector<std::uint8_t> file = ReadCookedTextureFile(path, m_streaming.GetBudget().MaximumPreparedBytes);
			const RhiTextureUploadDesc pixels = DecodeCookedTexture(path, std::move(file));
			m_defaultTextures[index] = CreateGpuTexture(m_dynamicRhi, commandList, path, pixels);
		}
		catch (const Diagnostics::Error& error)
		{
			const auto pathText = path.string();
			const char* reason = error.what();
			const std::string message = std::format("Default texture '{}' failed to load: {}", pathText, reason);
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
		}
	}

	++m_bindingRevision;
}

void TextureCache::SynchronizeSceneTextures(std::span<const std::string_view> references)
{
	decltype(m_sceneTextureKeys) sceneKeys;
	std::unordered_set<TextureKey> wantedKeys;
	for (const std::string_view reference : references)
	{
		const auto [item, bInserted] = sceneKeys.try_emplace(std::string(reference));
		if (!bInserted)
		{
			continue;
		}

		ResolvedTexturePath source = ResolveTexturePath(reference);
		const bool bInsert = static_cast<bool>(wantedKeys.insert(source.CacheKey).second);
		if (bInsert)
		{
			QueueSceneTexture(source);
		}

		item->second = std::move(source.CacheKey);
	}

	std::erase_if(
		m_pendingTextures,
		[&](const auto& pending)
		{
			const bool bContains = wantedKeys.contains(pending.first);
			if (bContains)
			{
				return false;
			}

			pending.second->Cancel();
			return true;
		});

	ReleaseSceneTextures(wantedKeys);
	m_sceneTextureKeys = std::move(sceneKeys);
}

// No frame is being recorded here, and the next one rebuilds its material table before it binds a texture.
void TextureCache::ReleaseSceneTextures(const std::unordered_set<TextureKey>& keptKeys) noexcept
{
	std::uint64_t releasedBytes = 0;
	const std::size_t releasedCount = std::erase_if(
		m_pathTextures,
		[&](auto& texture)
		{
			const bool bContains = keptKeys.contains(texture.first);
			if (bContains)
			{
				return false;
			}

			releasedBytes += texture.second.EstimatedByteSize;
			ReleaseGpuTexture(m_dynamicRhi, texture.second);

			return true;
		});
	const bool bHasReleasedCount = releasedCount != 0;
	if (bHasReleasedCount)
	{
		m_streaming.Retire(releasedBytes);
		++m_bindingRevision;
	}
}

void TextureCache::QueueSceneTexture(const ResolvedTexturePath& source)
{
	const bool bKnownTexture = m_pathTextures.contains(source.CacheKey) || m_pendingTextures.contains(source.CacheKey);
	if (bKnownTexture)
	{
		return;
	}

	std::error_code error;

	// The pixels are most of the file, so its size bounds what reading and decoding it may hold.
	const std::uintmax_t fileBytes = std::filesystem::file_size(source.Path, error);
	const bool bHasError = static_cast<bool>(error);
	if (bHasError)
	{
		const auto reason = error.message();
		const auto pathText = source.Path.string();
		const std::string message = std::format("Scene texture '{}' cannot be measured: {}", pathText, reason);
		Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
	}

	auto request = std::make_unique<SceneTextureRequest>(*this, source, fileBytes);
	StreamedAsset& admitted = m_streaming.Admit(std::move(request));
	m_pendingTextures.emplace(source.CacheKey, &admitted);
}

void TextureCache::UnloadSceneTextures() noexcept
{
	m_streaming.CancelAll();
	m_pendingTextures.clear();
	ReleaseSceneTextures({});
	m_sceneTextureKeys.clear();
}

void TextureCache::UpdateSceneTextures(RhiDeviceResources& deviceResources)
{
	RhiCommandList& graphicsCommandList = deviceResources.GetCurrentGraphicsCommandList();
	LoadDefaultTextures(graphicsCommandList);
	m_streaming.AdvancePreparations();

	m_frameUploads.clear();
	const bool bIndependentCopy = deviceResources.GetDynamicRhi().GetCapabilities().Queues.SupportsIndependent(RhiQueueType::Copy);
	const bool bSkipUpload = !bIndependentCopy || !m_streaming.HasPreparedAssets();
	if (bSkipUpload)
	{
		m_streaming.UploadPrepared(graphicsCommandList);
		return;
	}

	RhiCommandRecordingLease uploadLease = deviceResources.AcquireCommandRecordingLease(RhiQueueType::Copy);
	auto& commandList = uploadLease.GetCommandList();
	m_streaming.UploadPrepared(commandList);

	const bool bFrameUploadsEmpty = m_frameUploads.empty();
	if (bFrameUploadsEmpty)
	{
		return;
	}

	const RhiSubmissionToken uploadToken = deviceResources.SubmitCommandRecordingBatch(std::span(&uploadLease, 1));
	m_streaming.RecordUploadSubmission(uploadToken);
	deviceResources.QueueWait(RhiQueueType::Graphics, uploadToken);

	for (const RhiResourceHandle resource : m_frameUploads)
	{
		graphicsCommandList.TransitionResource(resource, RhiResourceState::Common, RhiResourceState::ShaderResource);
	}
}

const GpuTexture* TextureCache::ResolveTextureOrDefault(const std::string& texturePath, DefaultTexture fallback) const
{
	const bool bTexturePathEmpty = texturePath.empty();
	if (!bTexturePathEmpty)
	{
		const auto key = m_sceneTextureKeys.find(texturePath);
		const bool bMissingKey = key == m_sceneTextureKeys.end();
		if (bMissingKey)
		{
			return nullptr;
		}

		// A scene texture that is not resident yet is still loading, and shows its fallback until it arrives.
		const auto texture = m_pathTextures.find(key->second);
		const bool bFoundTexture = texture != m_pathTextures.end();
		if (bFoundTexture)
		{
			return &texture->second;
		}
	}

	auto textureOrDefault = &m_defaultTextures.at(static_cast<std::size_t>(fallback));
	return textureOrDefault;
}

bool TextureCache::IsTextureResident(const std::string& texturePath) const
{
	const auto key = m_sceneTextureKeys.find(texturePath);
	const bool bTexturePathEmpty = texturePath.empty();
	if (bTexturePathEmpty)
	{
		return true;
	}

	const bool bTextureResident = key != m_sceneTextureKeys.end() && m_pathTextures.contains(key->second);
	return bTextureResident;
}
