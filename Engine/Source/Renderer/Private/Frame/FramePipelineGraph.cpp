// Decides when the frame's render graph must be rebuilt and replaces it without disturbing frames in flight.

#include "Frame/FramePipeline.h"

#include "Passes/GBuffer/GBufferSettings.h"
#include "Passes/RenderFrame.h" // IWYU pragma: keep
#include "FrameGraph/FrameGraph.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Providers/RendererImageProviderStack.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "Passes/FrameHistory.h"
#include "Scene/RayTracing/RayTracingScene.h"
#include "Scene/RenderScene.h"
#include "View/RenderViewState.h"
#include "View/ViewportDisplaySettings.h"

RenderViewportExtent FramePipeline::ResolveOutputExtent() const noexcept
{
	if (!ShouldOutputToBackBuffer() && m_viewportRenderRequest.Extent.IsValid())
	{
		return m_viewportRenderRequest.Extent;
	}

	const RhiViewport backBufferViewport = m_deviceResources.GetDynamicRhi().GetPresentationService().GetBackBufferViewport();
	return {static_cast<std::uint32_t>(backBufferViewport.Width), static_cast<std::uint32_t>(backBufferViewport.Height)};
}

RenderFrameGraphSettings FramePipeline::ResolveFrameGraphSettings() const noexcept
{
	const RenderViewportExtent outputExtent = ResolveOutputExtent();
	const ResolvedViewportDisplaySettings displaySettings = ResolvedViewportDisplaySettings::Resolve(m_viewportRenderRequest.Exposure);
	const RenderViewportExtent configuredRenderExtent = m_imageProviders->ResolveRenderExtent(outputExtent);
	const bool bUseConfiguredRenderExtent = ResolveSceneUpscalingMethod(m_viewportRenderRequest.ViewMode) == SceneUpscalingMethod::ConfiguredProvider;

	return RenderFrameGraphSettings{
		.RenderExtent = bUseConfiguredRenderExtent ? configuredRenderExtent : outputExtent,
		.OutputExtent = outputExtent,
		.ExposureMeteringMethod = displaySettings.Exposure.MeteringMethod,
		.PresentationTarget = ShouldOutputToBackBuffer() ? FramePresentationTarget::BackBuffer : FramePresentationTarget::ViewportProduct
	};
}

bool FramePipeline::ShouldOutputToBackBuffer() const noexcept
{
	return m_viewportRenderRequest.ViewportId == 0;
}

void FramePipeline::CreateFrameGraph(const RenderFrameGraphSettings& settings) noexcept
{
	auto frameGraph = std::make_unique<FrameGraph>(m_deviceResources.GetDynamicRhi(), m_pipelineStateCache);
	m_frameHistory = CreateRenderFrameGraphResources(*frameGraph, settings).History;

	m_frameGraphSettings = settings;
	m_builtGBufferAlgorithm = CVarGBufferAlgorithm.Get();
	m_builtRayTracingRevision = m_renderScene->GetRayTracingRevision();
	m_builtShaderGeneration = m_pipelineStateCache.GetShaderGeneration();
	m_imageProviderFrameGraphKey = m_imageProviders->GetFrameGraphKey();
	m_frameGraph = std::move(frameGraph);
}

void FramePipeline::ReplaceFrameGraph(const RenderFrameGraphSettings& settings) noexcept
{
	m_frameExecutionRetirementQueue.Retire(m_deviceResources, std::move(m_frameGraph), std::move(m_renderFrames));
	AllocateRenderFrames();
	CreateFrameGraph(settings);
}

void FramePipeline::InvalidateViewHistory() noexcept
{
	InvalidateFrameHistory(*m_frameGraph, m_frameHistory);
	m_renderViewState->Invalidate();
	m_imageProviders->ResetHistory();
}

void FramePipeline::ApplyPendingResize() noexcept
{
	if (!m_pendingResize)
	{
		return;
	}

	const bool bPresentable = m_pendingResize->IsValid();
	m_pendingResize.reset();
	InvalidateViewHistory();
	if (bPresentable)
	{
		m_deviceResources.ResizeSwapChain();
		const RenderFrameGraphSettings settings = ResolveFrameGraphSettings();

		// The resize drained the GPU, so the previous graph and render frames are destroyed without retirement.
		AllocateRenderFrames();
		m_frameGraph.reset();
		CreateFrameGraph(settings);
	}
}

void FramePipeline::ReplaceFrameGraphIfChanged() noexcept
{
	const bool bProvidersChanged = m_imageProviders->GetFrameGraphKey() != m_imageProviderFrameGraphKey;
	if (bProvidersChanged)
	{
		m_imageProviders->UpdateSelection();
	}

	const RenderFrameGraphSettings settings = ResolveFrameGraphSettings();
	if (bProvidersChanged || HasFrameGraphInputChanged(settings))
	{
		InvalidateViewHistory();
		ReplaceFrameGraph(settings);
	}
}

bool FramePipeline::HasFrameGraphInputChanged(const RenderFrameGraphSettings& settings) const noexcept
{
	const bool bUsesRayTracingPipeline = m_renderScene->GetRayTracingScene().GetExecutionFrontend() == RayTracingTraceMode::Pipeline;
	const bool bRayTracingChanged = bUsesRayTracingPipeline && m_renderScene->GetRayTracingRevision() != m_builtRayTracingRevision;
	const bool bShaderPathChanged = CVarGBufferAlgorithm.Get() != m_builtGBufferAlgorithm || m_pipelineStateCache.GetShaderGeneration() != m_builtShaderGeneration;
	const bool bGraphChanged = settings != m_frameGraphSettings || bShaderPathChanged;
	return bGraphChanged || bRayTracingChanged;
}
