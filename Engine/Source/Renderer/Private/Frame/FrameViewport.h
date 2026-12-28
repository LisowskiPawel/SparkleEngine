// The viewport the frames render: what was last requested for it and the view state that carries its history between frames.

#pragma once

#include "Renderer/Public/Settings/EngineRenderingDenoisingTypes.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "View/MeshInstanceBatchBuilder.h"
#include "View/RenderViewState.h"

#include <utility>

class RhiDeviceResources;
class RhiPresentationService;
class TaskLanes;
struct RenderFrame;
struct RenderViewCameraData;

class FrameViewport final
{
public:
	explicit FrameViewport(const TaskLanes& tasks) noexcept;

	void SubmitRequest(ViewportRenderRequest request) noexcept { m_request = std::move(request); }

	const ViewportRenderRequest& GetRequest() const noexcept { return m_request; }

	// Viewport zero is the window; the UI shows every other viewport from the frame's final colour.
	bool PresentsToBackBuffer() const noexcept { return m_request.ViewportId == 0; }

	void InvalidateHistory() noexcept { m_viewState.Invalidate(); }

	// Follows the upscaler and denoiser settings. What a feature that is no longer used kept is freed after the GPU is done with it.
	void UpdateImageFeatures(RhiDeviceResources& deviceResources) noexcept;
	// Builds the frame's view of its scene and hands the frame the history the view's previous frame left.
	void BuildView(RenderFrame& frame, const RenderViewCameraData& camera, const RhiPresentationService& presentation);

private:
	RenderViewportExtent ResolveOutputExtent(const RhiPresentationService& presentation) const noexcept;

	ViewportRenderRequest m_request = {};
	UpscalerKind m_upscaler = UpscalerKind::Linear;
	LightingDenoiserKind m_lightingDenoiser = LightingDenoiserKind::Linear;
	RenderViewState m_viewState;
	MeshInstanceBatchBuilder m_meshInstanceBatchBuilder;
};
