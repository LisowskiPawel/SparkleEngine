// Which textures the scene wants, and the loading started on their behalf.

#include "PCH.h"
#include "Textures/TextureCache.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Textures/CookedTextureLoader.h"

#include <algorithm>
#include <format>
#include <string>
#include <unordered_set>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_textureCacheLogger, "Renderer.TextureCache");

void TextureCache::LoadDefaultTextures(RhiCommandList& commandList)
{
	if (m_semanticDefaults.back() != nullptr)
	{
		return;
	}

	for (std::size_t index = 0; index < m_semanticDefaults.size(); ++index)
	{
		const std::filesystem::path texturePath = DefaultTexturePaths[index];
		const std::optional<ResolvedTexturePath> source = ResolveTexturePath(texturePath);
		if (!source)
		{
			const std::string message = std::format("Default texture '{}' could not be resolved.", texturePath.string());
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
		}

		auto existing = m_defaultTextures.find(source->CacheKey);
		if (existing == m_defaultTextures.end())
		{
			try
			{
				const std::uint64_t limit = m_residency.GetBudget().MaximumDecodedBytes;
				std::vector<std::uint8_t> payload = ReadCookedTexturePayload(source->Path, limit);
				const RhiTextureUploadDesc decoded = DecodeCookedTexture(source->Path, std::move(payload), limit);
				const GpuTexture texture = m_textureFactory.Create(source->Path, decoded, commandList);
				existing = m_defaultTextures.emplace(source->CacheKey, texture).first;
			}
			catch (const Diagnostics::Error& error)
			{
				const std::string message = std::format("Default texture '{}' failed to load: {}", source->Path.string(), error.what());
				Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
			}
		}
		m_semanticDefaults[index] = &existing->second;
	}
	++m_bindingRevision;
}

void TextureCache::QueueSceneTexture(const ResolvedTexturePath& source, std::uint32_t generation)
{
	if (m_defaultTextures.contains(source.CacheKey))
	{
		return;
	}
	const auto active = m_pathTextures.find(source.CacheKey);
	if (active != m_pathTextures.end() && active->second.SceneGeneration == generation)
	{
		return;
	}
	if (FindRequest(source.CacheKey, generation))
	{
		return;
	}

	const AssetResidencyBudget& budget = m_residency.GetBudget();
	const std::uint64_t maximumDecodedBytes = std::min(budget.MaximumDecodedBytes, budget.MaximumPendingUploadBytes);
	TextureRequest request;
	request.Source = source;
	request.SceneGeneration = generation;
	request.DecodeReservationBytes = GetCookedTextureDecodeReservation(source.Path, maximumDecodedBytes);
	m_requests.push_back(std::move(request));
}

void TextureCache::CancelRequest(TextureRequest& request) noexcept
{
	request.bWanted = false;
	if (request.Load)
	{
		request.Load->Cancel();
		return;
	}
	m_residency.Cancel(request.Residency);
	request.Decoded.reset();
}

void TextureCache::SynchronizeSceneTextures(std::span<const std::string_view> references, std::uint32_t generation)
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

		const std::filesystem::path path(reference);
		std::optional<ResolvedTexturePath> source = ResolveTexturePath(path);
		if (!source)
		{
			const std::string message = std::format("Cooked scene texture '{}' could not be resolved.", path.string());
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
		}
		if (wantedKeys.insert(source->CacheKey).second)
		{
			QueueSceneTexture(*source, generation);
		}
		item->second = std::move(source->CacheKey);
	}

	for (TextureRequest& request : m_requests)
	{
		const bool bStillWanted = request.SceneGeneration == generation && wantedKeys.contains(request.Source.CacheKey);
		if (request.bWanted && !bStillWanted)
		{
			CancelRequest(request);
		}
	}

	bool bRetiredTexture = false;
	const std::uint64_t nextBindingRevision = m_bindingRevision + 1u;
	for (auto texture = m_pathTextures.begin(); texture != m_pathTextures.end();)
	{
		const bool bCurrentGeneration = texture->second.SceneGeneration == generation;
		if (bCurrentGeneration && wantedKeys.contains(texture->first))
		{
			++texture;
			continue;
		}

		m_retiredTextures.push_back({.BindingRevision = nextBindingRevision, .Texture = texture->second.Texture});
		texture = m_pathTextures.erase(texture);
		bRetiredTexture = true;
	}

	if (bRetiredTexture || m_sceneTextureGeneration != generation)
	{
		m_bindingRevision = nextBindingRevision;
	}
	m_sceneTextureGeneration = generation;
	m_sceneTextureKeys = std::move(sceneKeys);
}

void TextureCache::LaunchPendingRequests()
{
	const std::size_t activeLoadCount = static_cast<std::size_t>(std::count_if(m_requests.begin(), m_requests.end(), [](const TextureRequest& request) noexcept { return request.Load != nullptr; }));

	std::size_t availableSlots = activeLoadCount < kMaximumConcurrentLoads ? kMaximumConcurrentLoads - activeLoadCount : 0;
	for (std::size_t requestIndex = 0; requestIndex < m_requests.size(); ++requestIndex)
	{
		TextureRequest& request = m_requests[requestIndex];
		if (availableSlots == 0)
		{
			return;
		}
		if (request.Load || !request.bWanted)
		{
			continue;
		}

		if (request.Residency.State == AssetResidencyState::Queued && !m_residency.BeginRequest(request.Residency))
		{
			continue;
		}
		if (!m_residency.BeginDecoding(request.Residency, request.DecodeReservationBytes))
		{
			continue;
		}
		try
		{
			auto load = std::make_unique<CookedTextureLoad>(m_io, m_cpu, request.Source.Path, request.DecodeReservationBytes);
			load->Start(static_cast<std::uint32_t>(requestIndex));
			request.Load = std::move(load);
		}
		catch (...)
		{
			m_residency.Cancel(request.Residency);
			throw;
		}
		--availableSlots;
	}
}

void TextureCache::ConsumeCompletedRequests() noexcept
{
	bool bAcceptedPayload = false;
	for (TextureRequest& request : m_requests)
	{
		if (!request.Load || !request.Load->IsSettled())
		{
			continue;
		}

		if (!request.bWanted)
		{
			m_residency.Cancel(request.Residency);
			request.Load.reset();
			continue;
		}
		RhiTextureUploadDesc texture;
		try
		{
			texture = request.Load->TakeTexture();
		}
		catch (const std::exception& error)
		{
			const std::string message = std::format("Texture generation {} for '{}' failed: {}", request.SceneGeneration, request.Source.Path.string(), error.what());
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
		}
		catch (...)
		{
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "Unknown texture decode failure.");
		}
		request.Load.reset();

		const std::uint64_t decodedBytes = texture.GetPayload().size();
		if (!m_residency.PublishReadyForUpload(request.Residency, decodedBytes, decodedBytes))
		{
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "Texture generation exceeded reserved residency capacity.");
		}

		request.Decoded.emplace(std::move(texture));
		bAcceptedPayload = true;
	}
	if (bAcceptedPayload)
	{
		ValidateSceneTextureCapacity();
	}

	std::erase_if(
		m_requests,
		[](const TextureRequest& request) noexcept
		{
			const bool bTerminal = request.Residency.State == AssetResidencyState::Retired;
			return bTerminal && !request.Load && !request.Decoded && !request.Uploaded;
		});
}

void TextureCache::ValidateSceneTextureCapacity() const noexcept
{
	std::uint64_t wantedBytes = 0;
	for (const auto& entry : m_pathTextures)
	{
		wantedBytes += entry.second.Texture.EstimatedByteSize;
	}
	for (const TextureRequest& request : m_requests)
	{
		if (request.bWanted)
		{
			wantedBytes += request.Residency.UploadBytes;
		}
	}
	const std::uint64_t capacity = m_residency.GetBudget().MaximumResidentBytes;
	if (wantedBytes > capacity)
	{
		const std::string message = std::format(
			"Scene texture generation {} requires at least {} bytes, exceeding its {}-byte residency budget. Reduce texture storage or resolution.",
			m_sceneTextureGeneration,
			wantedBytes,
			capacity);
		Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
	}
}
