// The viewport the frames render: what was last requested for it and the view state that carries its history between frames.

#include "Frame/FrameViewport.h"

#include "Passes/RenderFrame.h"
#include "RHI/Public/Presentation/RhiBackBuffer.h"

FrameViewport::FrameViewport(const TaskLanes& tasks) noexcept :
	m_meshInstanceBatchBuilder(tasks)
{
}

RenderViewportExtent FrameViewport::ResolveOutputExtent(const RhiBackBuffer& backBuffer) const noexcept
{
	const bool bHasOffscreenTarget = !PresentsToBackBuffer() && m_request.Extent.IsValid();
	if (bHasOffscreenTarget)
	{
		return m_request.Extent;
	}

	const RhiViewport viewport = backBuffer.GetViewport();
	RenderViewportExtent outputExtent = {static_cast<std::uint32_t>(viewport.Width), static_cast<std::uint32_t>(viewport.Height)};
	return outputExtent;
}

void FrameViewport::BuildView(RenderFrame& frame, const RenderViewCameraData& camera, const RhiBackBuffer& backBuffer)
{
	RenderView& view = frame.View;
	const RenderViewportExtent outputExtent = ResolveOutputExtent(backBuffer);
	BuildRenderView(view, camera, m_request, outputExtent);

	m_viewState.UpdateTemporal(view, m_request.ViewportId, camera, frame.FrameId);
	m_meshInstanceBatchBuilder.Build(frame.Scene.Geometry, view);
}
