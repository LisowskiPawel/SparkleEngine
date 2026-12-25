// The order in which a frame is rendered, from accepting a submission to presenting it.

#include "Frame/FramePipeline.h"

#include "UI/UiFrameRenderer.h"
#include "Passes/RenderFrame.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "Providers/RendererImageProviderStack.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "Scene/Preparation/RenderScenePreparation.h"
#include "Scene/RenderScene.h"
#include "Meshes/GpuMeshCache.h"
#include "Textures/TextureCache.h"
#include "View/RenderViewPreparation.h"
#include "View/RenderViewState.h"
#include "Viewport/ViewportCaptureService.h"
#include "Platform/Public/Threading/TaskLanes.h"

FramePipeline::FramePipeline(RhiDeviceResources& deviceResources, PipelineStateCache& pipelineStateCache, const TaskLanes& tasks, bool bEnableUiRenderPackets) :
	m_deviceResources(deviceResources),
	m_pipelineStateCache(pipelineStateCache),
	m_frameScheduler(tasks.GetFrameCritical())
{
	enki::TaskScheduler* io = tasks.GetBlockingIo();
	enki::TaskScheduler* cpu = tasks.GetBackground();
	DynamicRhi& rhi = m_deviceResources.GetDynamicRhi();
	m_gpuMeshCache = std::make_unique<GpuMeshCache>(rhi, m_deviceResources, cpu);

	m_textureCache = std::make_unique<TextureCache>(
		rhi.GetResourceService(),
		rhi.GetDescriptorService(),
		rhi.GetUploadService(),
		m_deviceResources,
		io,
		cpu);

	m_renderScenePreparation = std::make_unique<RenderScenePreparation>(m_frameScheduler, *m_gpuMeshCache, *m_textureCache);
	m_renderViewPreparation = std::make_unique<RenderViewPreparation>(m_frameScheduler);
	m_renderViewState = std::make_unique<RenderViewState>();
	m_renderScene = std::make_unique<RenderScene>(*m_gpuMeshCache, *m_textureCache, rhi);
	m_imageProviders = std::make_unique<RendererImageProviderStack>(rhi, m_deviceResources);
	m_uiFrameRenderer = std::make_unique<UiFrameRenderer>(m_deviceResources, bEnableUiRenderPackets);
	m_viewportCaptureService = std::make_unique<ViewportCaptureService>(m_deviceResources);

	AllocateRenderFrames();
	const RenderFrameGraphSettings settings = ResolveFrameGraphSettings();
	CreateFrameGraph(settings);
}

void FramePipeline::AllocateRenderFrames()
{
	m_renderFrames.clear();
	m_renderFrames.resize(m_deviceResources.GetDynamicRhi().GetCapabilities().MaximumFramesInFlight);
	for (std::unique_ptr<RenderFrame>& renderFrame : m_renderFrames)
	{
		renderFrame = std::make_unique<RenderFrame>();
	}
}

FramePipeline::~FramePipeline() noexcept = default;

UiTextureHandle FramePipeline::GetViewportPresentationTexture() const noexcept
{
	return m_viewportRenderProducts.FinalColorLdr.IsValid() ? m_uiFrameRenderer->GetViewportTexture() : UiTextureHandle{};
}

void FramePipeline::BeginViewportCapture(std::promise<RhiCaptureReadback> completion)
{
	m_viewportCaptureService->BeginCapture(std::move(completion), m_viewportRenderProducts, *m_frameGraph, m_frameId);
}

void FramePipeline::CompleteViewportCapture()
{
	m_viewportCaptureService->CompleteCapture();
}

void FramePipeline::RequestResize(RenderViewportExtent extent, bool bMinimized) noexcept
{
	m_pendingResize = bMinimized ? RenderViewportExtent{} : extent;
}

void FramePipeline::OnRender(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta, const UiRenderPacket& ui) noexcept
{
	SettleCompletedGpuWork();
	if (!AcceptFrameSubmission(submission))
	{
		return;
	}

	ApplyPendingResize();
	if (!BeginBackendFrame())
	{
		return;
	}

	ReplaceFrameGraphIfChanged();
	UploadSceneAssets();
	const RenderFrame& frame = PrepareSceneAndView(submission.Camera, unscaledDelta);
	UpdateTemporalHistory(frame);
	m_viewportRenderProducts = AddFramePasses(frame);
	m_frameGraph->Compile();
	m_frameGraph->Execute(m_deviceResources, m_frameScheduler);
	SubmitAndPresent(ui);
}

void FramePipeline::SettleCompletedGpuWork() noexcept
{
	m_frameExecutionRetirementQueue.Poll(m_deviceResources);
	m_imageProviders->PollRetiredGenerations();
	m_pipelineStateCache.PollRetiredGenerations();
	m_textureCache->PollResidency();
	m_gpuMeshCache->PollResidency();
	m_renderScene->PromoteResidentGpuMeshes();
}

bool FramePipeline::AcceptFrameSubmission(RenderFrameSubmission& submission) noexcept
{
	if (submission.FrameId <= m_frameId)
	{
		return false;
	}

	const bool bSceneReset = submission.Scene.Structural.bResetScene;
	if (!m_renderScene->Apply(std::move(submission.Scene)))
	{
		return false;
	}

	m_frameId = submission.FrameId;
	if (bSceneReset)
	{
		InvalidateViewHistory();
	}

	return true;
}

bool FramePipeline::BeginBackendFrame() noexcept
{
	if (!m_deviceResources.BeginFrame(m_frameId))
	{
		m_viewportRenderProducts = ViewportFrameProducts{.Generation = m_viewportRenderProducts.Generation};
		return false;
	}

	m_uiFrameRenderer->BeginFrame();
	return true;
}

void FramePipeline::SubmitAndPresent(const UiRenderPacket& packet) noexcept
{
	m_uiFrameRenderer->Render(packet, m_frameGraph.get(), m_viewportRenderProducts);
	m_deviceResources.SubmitFrame(m_frameId);

	const RhiSubmissionToken graphicsToken = m_deviceResources.GetLastSubmittedToken(RhiQueueType::Graphics);
	m_textureCache->RecordUploadSubmission(graphicsToken);
	m_gpuMeshCache->RecordUploadSubmission(graphicsToken);
	m_deviceResources.AdvanceFrameInFlight();
}
