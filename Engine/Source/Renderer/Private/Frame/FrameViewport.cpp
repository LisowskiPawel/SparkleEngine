// The viewport the frames render: what was last requested for it and the view state that carries its history between frames.

#include "Frame/FrameViewport.h"

#include "Passes/RenderFrame.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"

FrameViewport::FrameViewport(const TaskLanes& tasks) noexcept :
	m_meshInstanceBatchBuilder(tasks)
{
}

RenderViewportExtent FrameViewport::ResolveOutputExtent(const RhiPresentationService& presentation) const noexcept
{
	const bool bHasOffscreenTarget = !PresentsToBackBuffer() && m_request.Extent.IsValid();
	if (bHasOffscreenTarget)
	{
		return m_request.Extent;
	}

	const RhiViewport backBuffer = presentation.GetBackBufferViewport();
	RenderViewportExtent outputExtent = {static_cast<std::uint32_t>(backBuffer.Width), static_cast<std::uint32_t>(backBuffer.Height)};
	return outputExtent;
}

void FrameViewport::BuildView(RenderFrame& frame, const RenderViewCameraData& camera, const RhiPresentationService& presentation)
{
	RenderView& view = frame.View;
	const RenderViewportExtent outputExtent = ResolveOutputExtent(presentation);
	BuildRenderView(view, camera, m_request, outputExtent);

	m_viewState.BeginFrame(m_request, camera);
	frame.History = &m_viewState.GetHistory();
	DiscardRestirHistoryOfChangedLighting(frame.History->RestirLighting, frame.Scene);

	m_viewState.UpdateTemporal(view, frame.FrameId);
	m_meshInstanceBatchBuilder.Build(frame.Scene, view);
}
