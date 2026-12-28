// The viewport the frames render: what was last requested for it and the view state that carries its history between frames.

#include "Frame/FrameViewport.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Passes/Lighting/Denoising/LightingDenoisingPasses.h"
#include "Passes/PostProcessing/Upscaling/UpscalingPasses.h"
#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_frameViewportLogger, "Renderer.Viewport");

FrameViewport::FrameViewport(const TaskLanes& tasks) noexcept :
	m_meshInstanceBatchBuilder(tasks)
{
}

void FrameViewport::UpdateImageFeatures(RhiDeviceResources& deviceResources) noexcept
{
	const UpscalerKind upscaler = SelectUpscaler();
	const LightingDenoiserKind lightingDenoiser = SelectLightingDenoiser();
	if (upscaler == m_upscaler && lightingDenoiser == m_lightingDenoiser)
	{
		return;
	}

	deviceResources.WaitForIdle();
	ReleaseUpscaler(m_upscaler);
	ReleaseLightingDenoiser(m_lightingDenoiser);
	InvalidateHistory();
	m_upscaler = upscaler;
	m_lightingDenoiser = lightingDenoiser;
	SPDLOG_LOGGER_INFO(g_frameViewportLogger, "Lighting denoiser: {}. Upscaler: {}.", GetLightingDenoiserName(lightingDenoiser), GetUpscalerName(upscaler));
}

RenderViewportExtent FrameViewport::ResolveOutputExtent(const RhiPresentationService& presentation) const noexcept
{
	if (!PresentsToBackBuffer() && m_request.Extent.IsValid())
	{
		return m_request.Extent;
	}
	const RhiViewport backBuffer = presentation.GetBackBufferViewport();
	return {static_cast<std::uint32_t>(backBuffer.Width), static_cast<std::uint32_t>(backBuffer.Height)};
}

void FrameViewport::BuildView(RenderFrame& frame, const RenderViewCameraData& camera, const RhiPresentationService& presentation)
{
	RenderView& view = frame.View;
	// Display-referred debug values have nothing to gain from an upscaler that expects light.
	view.upscaler = IsSceneColorHdr(m_request.ViewMode) ? m_upscaler : UpscalerKind::Linear;
	view.upscalerQualityMode = CVarUpscalerQualityMode.Get();
	view.lightingDenoiser = m_lightingDenoiser;

	const RenderViewportExtent outputExtent = ResolveOutputExtent(presentation);
	const RenderViewportExtent renderExtent = ResolveRenderExtent(view.upscaler, view.upscalerQualityMode, outputExtent);
	BuildRenderView(view, camera, m_request, renderExtent, outputExtent);

	m_viewState.BeginFrame(m_request, camera);
	frame.History = &m_viewState.GetHistory();
	DiscardRestirHistoryOfChangedLighting(frame.History->RestirLighting, frame.Scene);
	DiscardStaleLightingDenoisingHistory(frame, camera);

	const bool bJittered = UpscalerIntegratesJitter(view.upscaler) || LightingDenoiserIntegratesJitter(frame);
	m_viewState.UpdateTemporal(view, frame.FrameId, bJittered);
	m_meshInstanceBatchBuilder.Build(frame.Scene, view);
}
