// Keeps the textures the scene uses resident on the GPU, within budget and without stalling the frame.

#pragma once

#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Resources/AssetStreaming.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "Textures/GpuTexture.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class DynamicRhi;
class RhiCommandList;
class RhiCommandListExecutor;
class RhiDeviceResources;
class TaskLanes;

class TextureCache final
{
public:
	TextureCache(DynamicRhi& dynamicRhi, const RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks);
	~TextureCache() noexcept;

	TextureCache(const TextureCache&) = delete;
	TextureCache& operator=(const TextureCache&) = delete;
	TextureCache(TextureCache&&) = delete;
	TextureCache& operator=(TextureCache&&) = delete;

	void SynchronizeSceneTextures(std::span<const std::string_view> references);
	void UpdateSceneTextures(RhiDeviceResources& deviceResources);

	void RecordUploadSubmission(RhiSubmissionToken token) noexcept { m_streaming.RecordUploadSubmission(token); }

	void PollResidency() noexcept { m_streaming.SettleUploads(); }

	void UnloadSceneTextures() noexcept;

	const GpuTexture* ResolveTextureOrDefault(const std::string& texturePath, DefaultTexture fallback) const;

	// False while a scene texture is still loading. An empty path means the default texture, which always is.
	bool IsTextureResident(const std::string& texturePath) const;

	// Changes whenever a texture arrives or leaves; a material table built at another revision may bind released textures.
	std::uint64_t GetBindingRevision() const noexcept { return m_bindingRevision; }

private:
	class SceneTextureRequest;
	using TextureKey = std::wstring;

	struct ResolvedTexturePath final
	{
		std::filesystem::path Path;
		TextureKey CacheKey;
	};

	void LoadDefaultTextures(RhiCommandList& commandList);
	void QueueSceneTexture(const ResolvedTexturePath& source);
	void ReleaseSceneTextures(const std::unordered_set<TextureKey>& keptKeys) noexcept;
	static ResolvedTexturePath ResolveTexturePath(const std::filesystem::path& texturePath);

	DynamicRhi& m_dynamicRhi;
	std::array<GpuTexture, static_cast<std::size_t>(DefaultTexture::Count)> m_defaultTextures;
	std::unordered_map<std::string, TextureKey> m_sceneTextureKeys;
	std::unordered_map<TextureKey, GpuTexture> m_pathTextures;
	std::unordered_map<TextureKey, StreamedAsset*> m_pendingTextures;

	// When a copy queue wrote this frame's uploads, the graphics queue still has to make them readable.
	std::vector<RhiResourceHandle> m_frameUploads;
	std::uint64_t m_bindingRevision = 0;

	// Destroyed first: its requests release their textures through the members above.
	AssetStreaming m_streaming;
};
