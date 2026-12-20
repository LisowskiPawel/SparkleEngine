#include "PCH.h"
#include "Textures/TextureCache.h"

#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Commands/RenderCommandList.h"
#include "RHI/Public/Resources/RhiResourceService.h"
#include "Textures/CookedTextureLoader.h"

#include <algorithm>
#include <format>
#include <string>
#include <unordered_set>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_textureCacheLogger, "Renderer.TextureCache");

void TextureCache::LoadDefaultTextures(RenderCommandList& commandList, std::vector<RhiResourceHandle>& uploadedResources)
{
	if (ResolveDefaultSkyTexture())
	{
		return;
	}

	for (std::size_t index = 0; index < m_semanticDefaults.size(); ++index)
	{
		const std::filesystem::path texturePath = DefaultTexturePaths[index];
		const auto source = ResolveTexturePath(texturePath);
		if (!source)
		{
			const auto message = std::format("Default texture '{}' could not be resolved.", texturePath.string());
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
		}

		auto existing = m_defaultTextures.find(source->CacheKey);
		if (existing == m_defaultTextures.end())
		{
			try
			{
				const auto limit = m_residency.GetBudget().MaximumDecodedBytes;
				const auto payload = ReadCookedTexturePayload(source->Path, limit);
				const auto decoded = DecodeCookedTexture(payload, limit);
				auto texture = m_textureFactory.Create(source->Path, decoded, commandList);
				uploadedResources.push_back(m_resourceService.GetResourceHandle(texture.Resource));
				existing = m_defaultTextures.emplace(source->CacheKey, texture).first;
			}
			catch (const Diagnostics::Error& error)
			{
				const auto message = std::format("Default texture '{}' failed to load: {}", source->Path.string(), error.what());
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
	if (active != m_pathTextures.end() && active->second.Generation.Generation == generation)
	{
		return;
	}
	if (FindRequest(source.CacheKey, generation))
	{
		return;
	}

	const auto& budget = m_residency.GetBudget();
	const auto maximumDecodedBytes = std::min(budget.MaximumDecodedBytes, budget.MaximumPendingUploadBytes);
	const auto decodeReservationBytes = GetCookedTextureDecodeReservation(source.Path, maximumDecodedBytes);
	TextureRequest request;
	request.Source = source;
	request.Generation = {.AssetKey = MakeAssetKey(source.CacheKey), .Generation = generation};
	request.DecodeReservationBytes = decodeReservationBytes;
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
	(void) m_residency.Cancel(request.Generation);
	request.Decoded.reset();
}

void TextureCache::SynchronizeSceneTextures(std::span<const MaterialDesc> materials, std::string_view skyTexture, std::uint32_t generation)
{
	std::unordered_set<std::string_view> visitedReferences;
	std::unordered_set<TextureKey> wantedKeys;
	const auto admitTexture = [&](std::string_view reference)
	{
		if (!visitedReferences.insert(reference).second)
		{
			return;
		}

		const std::filesystem::path path(reference);
		const auto source = ResolveTexturePath(path);
		if (!source)
		{
			const auto message = std::format("Cooked scene texture '{}' could not be resolved.", path.string());
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
		}
		if (wantedKeys.insert(source->CacheKey).second)
		{
			QueueSceneTexture(*source, generation);
		}
	};

	for (const MaterialDesc& material : materials)
	{
		for (const auto& texture : material.textureReferences)
		{
			admitTexture(texture.texturePath);
		}
	}
	if (!skyTexture.empty())
	{
		admitTexture(skyTexture);
	}

	for (TextureRequest& request : m_requests)
	{
		request.bWanted = request.Generation.Generation == generation && wantedKeys.contains(request.Source.CacheKey);
		if (!request.bWanted)
		{
			CancelRequest(request);
		}
	}

	bool bRetiredTexture = false;
	const std::uint64_t nextBindingRevision = m_bindingRevision + 1u;
	for (auto texture = m_pathTextures.begin(); texture != m_pathTextures.end();)
	{
		const bool bCurrentGeneration = texture->second.Generation.Generation == generation;
		if (bCurrentGeneration && wantedKeys.contains(texture->first))
		{
			++texture;
			continue;
		}

		QueueTextureRetirement(texture->second, nextBindingRevision);
		texture = m_pathTextures.erase(texture);
		bRetiredTexture = true;
	}

	if (bRetiredTexture || m_sceneTextureGeneration != generation)
	{
		m_bindingRevision = nextBindingRevision;
	}
	m_sceneTextureGeneration = generation;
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

		const AssetResidencyState state = m_residency.GetState(request.Generation);
		if (state == AssetResidencyState::Unloaded)
		{
			if (!m_residency.HasRequestCapacity())
			{
				continue;
			}
			if (!m_residency.BeginGeneration(request.Generation.AssetKey, request.Generation.Generation))
			{
				Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "Texture generation could not enter residency.");
			}
		}
		else if (state != AssetResidencyState::Reading)
		{
			continue;
		}

		if (!m_residency.BeginDecoding(request.Generation, request.DecodeReservationBytes))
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
			(void) m_residency.Cancel(request.Generation);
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
			(void) m_residency.Cancel(request.Generation);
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
			const std::string message = std::format("Texture generation {} for '{}' failed: {}", request.Generation.Generation, request.Source.Path.string(), error.what());
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
		}
		catch (...)
		{
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "Unknown texture decode failure.");
		}
		request.Load.reset();

		const std::uint64_t decodedBytes = RendererTextureFactory::CalculatePayloadBytes(texture);
		if (!m_residency.PublishReadyForUpload(request.Generation, decodedBytes, decodedBytes))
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
		[this](const TextureRequest& request) noexcept
		{
			const auto state = m_residency.GetState(request.Generation);
			const bool bTerminal = !request.bWanted || state == AssetResidencyState::Retired;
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
			if (const auto* generation = m_residency.Find(request.Generation))
			{
				wantedBytes += generation->UploadBytes;
			}
		}
	}
	const auto capacity = m_residency.GetBudget().MaximumResidentBytes;
	if (wantedBytes > capacity)
	{
		const auto message = std::format(
			"Scene texture generation {} requires at least {} bytes, exceeding its {}-byte residency budget. Reduce texture storage or resolution.",
			m_sceneTextureGeneration,
			wantedBytes,
			capacity);
		Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, message);
	}
}
