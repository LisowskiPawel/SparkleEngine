#include "../PCH.h"

#include "Textures/TextureCache.h"

#include "Assets/Public/Cooked/CookedTextureReference.h"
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
	enkiTaskScheduler* io,
	enkiTaskScheduler* cpu) :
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
		ReleaseActiveTexture(entry.second);
	}
	for (RetiredTexture& texture : m_retiredTextures)
	{
		ReleaseActiveTexture(texture.Active);
	}
}

void TextureCache::UpdateSceneTextures(RenderDeviceServices& deviceServices)
{
	RenderCommandList& graphicsCommandList = deviceServices.GetCurrentGraphicsCommandList();
	const bool bUseCopyQueue = HasPendingSceneTextureUploads() && deviceServices.GetRenderHardwareInterface().GetCapabilities().Queues.SupportsIndependent(ERhiQueueType::Copy);

	RhiCommandRecordingLease uploadLease;
	RenderCommandList* uploadCommandList = &graphicsCommandList;
	if (bUseCopyQueue)
	{
		uploadLease = deviceServices.AcquireCommandRecordingLease(ERhiQueueType::Copy);
		uploadCommandList = &uploadLease.GetCommandList();
	}

	const std::vector<RhiResourceHandle> uploadedResources = LoadSceneTextures(*uploadCommandList);
	if (!bUseCopyQueue)
	{
		return;
	}

	const RhiSubmissionToken uploadToken = deviceServices.SubmitCommandRecordingLease(std::move(uploadLease));
	RecordUploadSubmission(uploadToken);
	deviceServices.QueueWait(ERhiQueueType::Graphics, uploadToken);
	for (const RhiResourceHandle resource : uploadedResources)
	{
		graphicsCommandList.TransitionResource(resource, ResourceState::Common, ResourceState::ShaderResource);
	}
}

std::vector<RhiResourceHandle> TextureCache::LoadSceneTextures(RenderCommandList& commandList)
{
	std::vector<RhiResourceHandle> uploadedResources;
	LoadDefaultTextures(commandList, uploadedResources);

	ConsumeCompletedRequests();
	LaunchPendingRequests();
	UploadReadyTextures(commandList, uploadedResources);
	return uploadedResources;
}

bool TextureCache::HasPendingSceneTextureUploads() const noexcept
{
	return std::any_of(
		m_requests.begin(),
		m_requests.end(),
		[this](const TextureRequest& request) noexcept { return request.bWanted && request.Decoded.has_value() && m_residency.GetState(request.Generation) == AssetResidencyState::ReadyForUpload; });
}

void TextureCache::RecordUploadSubmission(RhiSubmissionToken token) noexcept
{
	for (TextureRequest& request : m_requests)
	{
		if (request.Uploaded && !request.bUploadSubmitted)
		{
			if (!token.IsValid() || !m_residency.RecordUploadSubmission(request.Generation, token, request.Uploaded->EstimatedByteSize))
			{
				Diagnostics::Fatal(g_textureCacheLogger, __FILE__, __LINE__, "GPU texture upload submission could not enter residency.");
			}
			request.bUploadSubmitted = true;
		}
	}
}

void TextureCache::PollResidency() noexcept
{
	m_residency.Poll(m_submissions);
	ActivateResidentRequests();
}

void TextureCache::CommitBindingRevision(std::uint64_t bindingRevision) noexcept
{
	std::erase_if(
		m_retiredTextures,
		[&](RetiredTexture& texture)
		{
			if (texture.BindingRevision > bindingRevision)
			{
				return false;
			}
			ReleaseActiveTexture(texture.Active);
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
}

const RendererTexture* TextureCache::ResolveTextureReferenceOrSemanticDefault(const Assets::CookedTextureReference* textureReference, DefaultTexture defaultType) const
{
	if (textureReference != nullptr && textureReference->IsValid())
	{
		const auto source = ResolveTexturePath(textureReference->texturePath);
		if (!source)
		{
			return nullptr;
		}
		if (const RendererTexture* texture = FindPathTexture(source->CacheKey))
		{
			return texture;
		}
		const auto* request = FindRequest(source->CacheKey, m_sceneTextureGeneration);
		if (!request || !request->bWanted)
		{
			return nullptr;
		}
	}

	return m_semanticDefaults.at(static_cast<std::size_t>(defaultType));
}

const RendererTexture* TextureCache::ResolveDefaultSkyTexture() const noexcept
{
	return m_semanticDefaults[static_cast<std::size_t>(DefaultTexture::Sky)];
}
