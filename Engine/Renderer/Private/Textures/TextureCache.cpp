#include "../PCH.h"

#include "Textures/TextureCache.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Commands/RenderCommandList.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Commands/RhiCommandSubmissionService.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_textureCacheLogger, "Renderer.TextureCache");

TextureCache::TextureCache(
	RhiResourceService& resourceService,
	RhiDescriptorService& descriptorService,
	RhiUploadService& uploadService,
	RhiCommandSubmissionService& submissions,
	enki::TaskScheduler* io,
	enki::TaskScheduler* cpu) :
	m_resourceService(resourceService),
	m_textureFactory(resourceService, descriptorService, uploadService),
	m_submissions(submissions),
	m_io(io),
	m_cpu(cpu),
	m_residency(AssetResidencyBudget{.MaximumPendingUploadBytes = 512ull * 1024ull * 1024ull})
{
}

TextureCache::~TextureCache() noexcept
{
	for (auto& request : m_requests)
	{
		if (request.Load)
		{
			request.Load->Cancel();
		}
	}
	for (auto& request : m_requests)
	{
		if (request.Load)
		{
			request.Load->Join();
		}
		if (request.Uploaded)
		{
			m_textureFactory.Release(*request.Uploaded);
		}
	}
	for (auto& entry : m_defaultTextures)
	{
		m_textureFactory.Release(entry.second);
	}
	for (auto& entry : m_pathTextures)
	{
		m_textureFactory.Release(entry.second.Texture);
	}
	for (RetiredTexture& texture : m_retiredTextures)
	{
		m_textureFactory.Release(texture.Active.Texture);
	}
}

void TextureCache::UpdateSceneTextures(RenderDeviceServices& deviceServices)
{
	RenderCommandList& graphicsCommandList = deviceServices.GetCurrentGraphicsCommandList();
	LoadDefaultTextures(graphicsCommandList);
	ConsumeCompletedRequests();
	LaunchPendingRequests();

	const bool bIndependentCopy = deviceServices.GetRenderHardwareInterface().GetCapabilities().Queues.SupportsIndependent(ERhiQueueType::Copy);
	std::vector<RhiResourceHandle> uploadedResources;
	if (!bIndependentCopy || !HasPendingSceneTextureUploads())
	{
		UploadReadyTextures(graphicsCommandList, uploadedResources);
		return;
	}

	auto uploadLease = deviceServices.AcquireCommandRecordingLease(ERhiQueueType::Copy);
	UploadReadyTextures(uploadLease.GetCommandList(), uploadedResources);
	if (uploadedResources.empty())
	{
		return;
	}

	const RhiSubmissionToken uploadToken = deviceServices.SubmitCommandRecordingBatch(std::span(&uploadLease, 1));
	RecordUploadSubmission(uploadToken);
	deviceServices.QueueWait(ERhiQueueType::Graphics, uploadToken);
	for (const RhiResourceHandle resource : uploadedResources)
	{
		graphicsCommandList.TransitionResource(resource, ResourceState::Common, ResourceState::ShaderResource);
	}
}

bool TextureCache::HasPendingSceneTextureUploads() const noexcept
{
	return std::any_of(
		m_requests.begin(),
		m_requests.end(),
		[](const TextureRequest& request) noexcept { return request.bWanted && request.Decoded.has_value(); });
}

void TextureCache::RecordUploadSubmission(RhiSubmissionToken token) noexcept
{
	for (TextureRequest& request : m_requests)
	{
		if (!AssetResidency::RecordUploadSubmission(request.Residency, token))
		{
			Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "GPU texture upload submission could not enter residency.");
		}
	}
}

void TextureCache::PollResidency() noexcept
{
	m_residency.SettleRetirements(m_submissions);
	ActivateResidentRequests();
}

void TextureCache::CommitBindingRevision(std::uint64_t bindingRevision) noexcept
{
	if (m_retiredTextures.empty())
	{
		return;
	}
	const RhiSubmissionState lastUse = m_submissions.CaptureLastSubmittedState();
	std::erase_if(
		m_retiredTextures,
		[&](RetiredTexture& texture)
		{
			if (texture.BindingRevision > bindingRevision)
			{
				return false;
			}
			m_residency.Retire(texture.Active.Texture.EstimatedByteSize, lastUse);
			m_textureFactory.Release(texture.Active.Texture);
			return true;
		});
}

void TextureCache::UnloadSceneTextures() noexcept
{
	for (TextureRequest& request : m_requests)
	{
		CancelRequest(request);
	}
	if (!m_pathTextures.empty())
	{
		++m_bindingRevision;
		for (const auto& entry : m_pathTextures)
		{
			QueueTextureRetirement(entry.second, m_bindingRevision);
		}
		m_pathTextures.clear();
	}
	m_sceneTextureGeneration = 0;
	m_sceneTextureKeys.clear();
}

const RendererTexture* TextureCache::ResolveTextureOrDefault(const std::string& texturePath, DefaultTexture fallback) const
{
	if (!texturePath.empty())
	{
		const auto key = m_sceneTextureKeys.find(texturePath);
		if (key == m_sceneTextureKeys.end())
		{
			return nullptr;
		}
		if (const RendererTexture* texture = FindPathTexture(key->second))
		{
			return texture;
		}
		const auto* request = FindRequest(key->second, m_sceneTextureGeneration);
		if (!request)
		{
			return nullptr;
		}
	}

	return m_semanticDefaults.at(static_cast<std::size_t>(fallback));
}
