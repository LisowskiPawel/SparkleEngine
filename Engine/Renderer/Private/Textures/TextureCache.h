#pragma once

#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Resources/Residency/AssetResidency.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "Textures/CookedTextureLoad.h"
#include "Textures/RendererTexture.h"
#include "Textures/RendererTextureFactory.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct MaterialDesc;
class RenderCommandList;
class RenderDeviceServices;
class RhiCommandSubmissionService;
class RhiDescriptorService;
class RhiResourceService;
class RhiUploadService;
struct enkiTaskScheduler;

namespace Assets
{
	struct CookedTextureReference;
}

class TextureCache final
{
public:
	TextureCache(
		RhiResourceService& resourceService,
		RhiDescriptorService& descriptorService,
		RhiUploadService& uploadService,
		RhiCommandSubmissionService& submissions,
		enkiTaskScheduler* io,
		enkiTaskScheduler* cpu);
	~TextureCache() noexcept;

	TextureCache(const TextureCache&) = delete;
	TextureCache& operator=(const TextureCache&) = delete;
	TextureCache(TextureCache&&) = delete;
	TextureCache& operator=(TextureCache&&) = delete;

	void SynchronizeSceneTextures(std::span<const MaterialDesc> materials, std::string_view skyTexture, std::uint32_t generation);
	void UpdateSceneTextures(RenderDeviceServices& deviceServices);
	void RecordUploadSubmission(RhiSubmissionToken token) noexcept;
	void PollResidency() noexcept;
	void CommitBindingRevision(std::uint64_t bindingRevision) noexcept;

	void UnloadSceneTextures() noexcept;

	const RendererTexture* ResolveDefaultSkyTexture() const noexcept;
	const RendererTexture* ResolveTextureReferenceOrSemanticDefault(const Assets::CookedTextureReference* textureReference, DefaultTexture defaultType) const;

	std::uint64_t GetBindingRevision() const noexcept { return m_bindingRevision; }

private:
	using TextureKey = std::wstring;

	struct ResolvedTexturePath final
	{
		std::filesystem::path Path;
		TextureKey CacheKey;
	};

	struct TextureRequest final
	{
		ResolvedTexturePath Source;
		AssetGenerationHandle Generation;
		std::unique_ptr<CookedTextureLoad> Load;
		std::optional<RhiTextureUploadDesc> Decoded;
		std::optional<RendererTexture> Uploaded;
		std::uint64_t DecodeReservationBytes = 0;
		bool bUploadSubmitted = false;
		bool bWanted = true;
	};

	struct ActiveTexture final
	{
		AssetGenerationHandle Generation;
		RendererTexture Texture;
	};

	struct RetiredTexture final
	{
		std::uint64_t BindingRevision = 0;
		ActiveTexture Active;
	};

	static constexpr std::size_t kMaximumConcurrentLoads = 16;

	void LoadDefaultTextures(RenderCommandList& commandList, std::vector<RhiResourceHandle>& uploadedResources);
	std::vector<RhiResourceHandle> LoadSceneTextures(RenderCommandList& commandList);
	bool HasPendingSceneTextureUploads() const noexcept;
	void QueueSceneTexture(const ResolvedTexturePath& source, std::uint32_t generation);
	void CancelRequest(TextureRequest& request) noexcept;
	void LaunchPendingRequests();
	void ConsumeCompletedRequests() noexcept;
	void ValidateSceneTextureCapacity() const noexcept;
	void UploadReadyTextures(RenderCommandList& commandList, std::vector<RhiResourceHandle>& uploadedResources);
	void ActivateResidentRequests() noexcept;
	void QueueTextureRetirement(ActiveTexture texture, std::uint64_t bindingRevision);
	void ReleaseActiveTexture(ActiveTexture& texture) noexcept;
	const RendererTexture* FindPathTexture(const TextureKey& key) const noexcept;
	const TextureRequest* FindRequest(const TextureKey& key, std::uint32_t generation) const noexcept;
	std::optional<ResolvedTexturePath> ResolveTexturePath(const std::filesystem::path& texturePath) const noexcept;
	static std::uint64_t MakeAssetKey(const TextureKey& cacheKey);

	RhiResourceService& m_resourceService;
	RendererTextureFactory m_textureFactory;
	RhiCommandSubmissionService& m_submissions;
	enkiTaskScheduler* m_io;
	enkiTaskScheduler* m_cpu;
	AssetResidency m_residency;
	std::unordered_map<TextureKey, RendererTexture> m_defaultTextures;
	std::array<const RendererTexture*, static_cast<std::size_t>(DefaultTexture::Count)> m_semanticDefaults{};
	std::unordered_map<TextureKey, ActiveTexture> m_pathTextures;
	std::vector<RetiredTexture> m_retiredTextures;
	std::vector<TextureRequest> m_requests;
	std::uint32_t m_sceneTextureGeneration = 0;
	std::uint64_t m_bindingRevision = 0;
};
