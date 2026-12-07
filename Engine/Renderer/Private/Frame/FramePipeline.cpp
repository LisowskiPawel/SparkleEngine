#include "PCH.h"
#include "Frame/FramePipeline.h"

#include "UI/UiFrameRenderer.h"
#include "Frame/RenderFrame.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/ReferencePathTracer/ReferencePathTracerSession.h"
#include "Resources/History/FrameHistory.h"
#include "Diagnostics/RendererMemoryMonitor.h"
#include "Pipeline/RenderPassRuntimeCache.h"
#include "Providers/RendererImageProviderStack.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Rendering/RenderFrameSubmission.h"
#include "Scene/Preparation/RenderScenePreparation.h"
#include "Scene/RenderScene.h"
#include "Scene/RayTracing/RenderRayTracingScene.h"
#include "Meshes/GpuMeshCache.h"
#include "Textures/TextureCache.h"
#include "View/RenderViewPreparation.h"
#include "View/RenderViewState.h"
#include "Viewport/ViewportCaptureService.h"
#include "Viewport/ViewportRenderProductPublication.h"
#include "Window/Window.h"

FramePipeline::FramePipeline(
    Window& window,
    RenderDeviceServices& deviceServices,
    RenderPassRuntimeCache& renderPassRuntimeCache,
    RendererMemoryMonitor& memoryMonitor,
    enkiTaskScheduler* io,
    enkiTaskScheduler* cpu,
    enkiTaskScheduler* frameScheduler,
    bool bEnableUiRenderPackets) :
    m_window(window),
    m_deviceServices(deviceServices),
    m_renderPassRuntimeCache(renderPassRuntimeCache),
    m_memoryMonitor(memoryMonitor),
    m_frameScheduler(frameScheduler)
{
	RenderHardwareInterface& renderHardwareInterface = m_deviceServices.GetRenderHardwareInterface();
	m_gpuMeshCache = std::make_unique<GpuMeshCache>(renderHardwareInterface, m_deviceServices, cpu);

	m_textureCache = std::make_unique<TextureCache>(
	    renderHardwareInterface.GetResourceService(),
	    renderHardwareInterface.GetDescriptorService(),
	    renderHardwareInterface.GetUploadService(),
	    m_deviceServices,
	    io,
	    cpu);

	m_renderScenePreparation = std::make_unique<RenderScenePreparation>(m_frameScheduler, *m_gpuMeshCache, *m_textureCache);
	m_renderViewPreparation = std::make_unique<RenderViewPreparation>(m_frameScheduler);
	m_renderViewState = std::make_unique<RenderViewState>();

	m_renderScene = std::make_unique<RenderScene>(&m_deviceServices, *m_gpuMeshCache, *m_textureCache, renderHardwareInterface);

	m_imageProviders = std::make_unique<RendererImageProviderStack>(renderHardwareInterface, m_deviceServices);

	m_referencePathTracerSession = std::make_unique<ReferencePathTracerSession>(m_deviceServices, m_memoryMonitor, m_renderScene->GetRayTracingScene());

	m_uiFrameRenderer = std::make_unique<UiFrameRenderer>(m_deviceServices, bEnableUiRenderPackets);
	m_viewportCaptureService = std::make_unique<ViewportCaptureService>(m_deviceServices);
	m_windowExtent = {static_cast<std::uint32_t>(m_window.GetWidth()), static_cast<std::uint32_t>(m_window.GetHeight())};

	InitializeRenderFrames();
	InitializeFrameGraph(ResolveFrameGraphSettings());
}

void FramePipeline::InitializeRenderFrames()
{
	m_renderFrames.clear();
	m_renderFrames.resize(m_deviceServices.GetRenderHardwareInterface().GetCapabilities().Presentation.MaximumFramesInFlight);
	for (std::unique_ptr<RenderFrame>& renderFrame : m_renderFrames)
	{
		renderFrame = std::make_unique<RenderFrame>();
	}
}

FramePipeline::~FramePipeline() noexcept = default;

UiTextureHandle FramePipeline::GetViewportPresentationTexture() const noexcept
{
	return m_viewportRenderProducts.HasOutput(RenderOutputFlags::FinalColorLdr) ? m_uiFrameRenderer->GetViewportTexture() : UiTextureHandle{};
}

bool FramePipeline::BeginViewportCapture(ViewportCaptureId id, const ViewportCaptureRequest& request) noexcept
{
	return m_viewportCaptureService->BeginCapture(id, request, m_viewportRenderProducts, *m_frameGraph, m_frameId, m_renderScene->GetSceneGeneration(), m_imageProviders->GetGeneration());
}

std::vector<ViewportCaptureCompletion> FramePipeline::TakeCompletedViewportCaptures()
{
	return m_viewportCaptureService->TakeCompletedCaptures();
}

void FramePipeline::RequestResize(RenderViewportExtent extent, bool bMinimized) noexcept
{
	m_windowExtent = extent;
	m_bWindowMinimized = bMinimized;
	m_bResizePending = true;
}

void FramePipeline::OnRender(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta, const UiRenderPacket& ui) noexcept
{
	if (!BeginFrame(submission))
	{
		return;
	}

	PrepareFrame(submission.Camera, unscaledDelta);
	ExecuteFrame();
	SubmitAndPresent(ui);
}

bool FramePipeline::BeginFrame(RenderFrameSubmission& submission) noexcept
{
	PollFrameServices();
	if (!AcceptFrameSubmission(submission))
	{
		return false;
	}

	ApplyPendingResize();
	if (!BeginBackendFrame())
	{
		return false;
	}
	RefreshFrameResources();

	return true;
}

void FramePipeline::PollFrameServices() noexcept
{
	m_viewportCaptureService->Poll();
	m_frameExecutionRetirementQueue.Poll(m_deviceServices);
	m_imageProviders->PollRetiredGenerations();
	m_renderPassRuntimeCache.PollRetiredGenerations();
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
	if (!m_renderScene->Apply(submission.Scene.Structural, std::move(submission.Scene.Dynamic)))
	{
		return false;
	}

	m_frameId = submission.FrameId;
	if (bSceneReset)
	{
		InvalidateViewHistory(RenderViewInvalidationReason::SceneGeneration);
	}

	return true;
}

bool FramePipeline::BeginBackendFrame() noexcept
{
	if (!m_deviceServices.BeginFrame(m_frameId))
	{
		m_viewportRenderProducts.Clear();
		return false;
	}

	m_uiFrameRenderer->BeginFrame();

	m_memoryMonitor.Tick(m_frameId);
	return true;
}

void FramePipeline::PrepareFrame(const RenderViewCameraData& camera, std::chrono::duration<double> unscaledDelta)
{
	UploadSceneAssets();
	RenderFrame& frame = PrepareRenderFrame(camera, unscaledDelta);
	PrepareRenderingState(frame);
	const ViewportFrameProducts products = PrepareFrameGraph(frame);
	PublishViewportRenderProducts(m_viewportRenderProducts, m_viewportRenderRequest, products, m_frameGraphSettings.RenderExtent, m_frameGraphSettings.OutputExtent);
}

void FramePipeline::SubmitAndPresent(const UiRenderPacket& packet) noexcept
{
	m_uiFrameRenderer->Render(packet, m_frameGraph.get(), m_viewportRenderProducts);
	m_deviceServices.SubmitFrame(m_frameId);
	RecordFrameSubmission();
	m_deviceServices.AdvanceFrameInFlight();
}

void FramePipeline::RecordFrameSubmission() noexcept
{
	const RhiSubmissionToken graphicsToken = m_deviceServices.GetLastSubmittedToken(ERhiQueueType::Graphics);
	if (m_bFrameGraphExecutable)
	{
		m_referencePathTracerSession->OnFrameSubmitted(graphicsToken);
	}
	m_textureCache->RecordUploadSubmission(graphicsToken);
	m_gpuMeshCache->RecordUploadSubmission(graphicsToken);
}
