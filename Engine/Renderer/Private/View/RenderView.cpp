#include "PCH.h"

#include "View/RenderView.h"
#include "View/RenderViewBuilder.h"

void RenderView::ResetForReuse() noexcept
{
	auto retainedBatches = std::move(meshBatches);
	*this = {};
	meshBatches = std::move(retainedBatches);
	meshBatches.RasterInstanceSlots.clear();
	meshBatches.Batches.clear();
}

void RenderView::InitializeFromRequest(const RenderViewBuildRequest& request) noexcept
{
	ResetForReuse();
	viewportId = request.ViewportRequest.ViewportId;
	selection = request.ViewportRequest.ViewSelection;
	kind = request.ViewportRequest.ViewKind;
	viewMode = request.ViewportRequest.ViewMode;
	renderExtent = request.RenderExtent;
	outputExtent = request.OutputExtent;
	displaySettings = ResolvedViewportDisplaySettings::Resolve(request.ViewportRequest.Exposure);
	camera = request.Camera;
}
