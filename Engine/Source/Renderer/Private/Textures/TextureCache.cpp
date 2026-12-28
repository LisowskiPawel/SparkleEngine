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
#include "RHI/Public/Resources/RhiResourceService.h"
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

	void ReadSource() override { m_file = ReadCookedTextureFile(m_source.Path, GetReservedBytes()); }

	void Prepare() override { m_decoded = DecodeCookedTexture(m_source.Path, std::move(m_file)); }

	std::uint64_t GetUploadBytes() const noexcept override { return m_decoded.GetPayload().size(); }

	void Upload(RhiCommandList& commandList) override
	{
		m_uploaded = CreateGpuTexture(m_cache.m_dynamicRhi, commandList, m_source.Path, m_decoded);
		m_decoded = {};
		const RhiResourceHandle resource = m_cache.m_dynamicRhi.GetResourceService().GetResourceHandle(m_uploaded.Resource);
		m_cache.m_frameUploads.push_back(resource);
	}

	void Activate() override
	{
		if (!m_cache.m_pathTextures.try_emplace(m_source.CacheKey, m_uploaded).second)
		{
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "A scene texture path was activated twice.");
		}
		m_uploaded = {};
		m_cache.m_pendingTextures.erase(m_source.CacheKey);
		++m_cache.m_bindingRevision;
	}

	std::string Describe() const override { return std::format("Texture '{}'", m_source.Path.string()); }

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
	if (cacheKey.empty())
	{
		Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, std::format("Cooked texture '{}' could not be resolved.", texturePath.string()));
	}
	return {.Path = *resolvedPath, .CacheKey = std::move(cacheKey)};
}

void TextureCache::LoadDefaultTextures(RhiCommandList& commandList)
{
	if (m_defaultTextures.back())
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
			const std::string message = std::format("Default texture '{}' failed to load: {}", path.string(), error.what());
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
		if (wantedKeys.insert(source.CacheKey).second)
		{
			QueueSceneTexture(source);
		}
		item->second = std::move(source.CacheKey);
	}

	std::erase_if(
		m_pendingTextures,
		[&](const auto& pending)
		{
			if (wantedKeys.contains(pending.first))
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
			if (keptKeys.contains(texture.first))
			{
				return false;
			}
			releasedBytes += texture.second.EstimatedByteSize;
			ReleaseGpuTexture(m_dynamicRhi, texture.second);
			return true;
		});
	if (releasedCount != 0)
	{
		m_streaming.Retire(releasedBytes);
		++m_bindingRevision;
	}
}

void TextureCache::QueueSceneTexture(const ResolvedTexturePath& source)
{
	if (m_pathTextures.contains(source.CacheKey) || m_pendingTextures.contains(source.CacheKey))
	{
		return;
	}

	std::error_code error;
	// The pixels are most of the file, so its size bounds what reading and decoding it may hold.
	const std::uintmax_t fileBytes = std::filesystem::file_size(source.Path, error);
	if (error)
	{
		const std::string message = std::format("Scene texture '{}' cannot be measured: {}", source.Path.string(), error.message());
		Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
	}
	StreamedAsset& admitted = m_streaming.Admit(std::make_unique<SceneTextureRequest>(*this, source, fileBytes));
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
	if (!bIndependentCopy || !m_streaming.HasPreparedAssets())
	{
		m_streaming.UploadPrepared(graphicsCommandList);
		return;
	}

	RhiCommandRecordingLease uploadLease = deviceResources.AcquireCommandRecordingLease(RhiQueueType::Copy);
	m_streaming.UploadPrepared(uploadLease.GetCommandList());
	if (m_frameUploads.empty())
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
	if (!texturePath.empty())
	{
		const auto key = m_sceneTextureKeys.find(texturePath);
		if (key == m_sceneTextureKeys.end())
		{
			return nullptr;
		}
		// A scene texture that is not resident yet is still loading, and shows its fallback until it arrives.
		const auto texture = m_pathTextures.find(key->second);
		if (texture != m_pathTextures.end())
		{
			return &texture->second;
		}
	}
	return &m_defaultTextures.at(static_cast<std::size_t>(fallback));
}

bool TextureCache::IsTextureResident(const std::string& texturePath) const
{
	const auto key = m_sceneTextureKeys.find(texturePath);
	return texturePath.empty() || (key != m_sceneTextureKeys.end() && m_pathTextures.contains(key->second));
}
