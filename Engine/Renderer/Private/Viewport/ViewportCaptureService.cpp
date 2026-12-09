#include "PCH.h"

#include "Viewport/ViewportCaptureService.h"

#include "Viewport/ViewportFrameProducts.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

bool ViewportCaptureService::ResolveSource(const ViewportFrameProducts& products, FrameGraph& frameGraph, RenderOutputFlags output, RhiTextureCaptureRequest& source, std::string& failureReason)
{
	const FrameGraphTextureHandle texture = products.FindTexture(output);
	if (!texture.IsValid())
	{
		failureReason = "Viewport output is not available";
		return false;
	}

	source.Resource = frameGraph.ResolveResource(texture);
	if (!source.Resource)
	{
		failureReason = "Viewport output resource is not available";
		return false;
	}

	const RenderViewportExtent extent = output == RenderOutputFlags::FinalColorLdr ? products.OutputExtent : products.RenderExtent;
	source.Width = extent.Width;
	source.Height = extent.Height;
	source.SourceFormat = frameGraph.GetTextureFormat(texture);
	source.SourceState = frameGraph.GetTrackedResourceState(texture.GetResourceHandle());
	return true;
}

ViewportCaptureService::ViewportCaptureService(RenderDeviceServices& deviceServices) noexcept :
    m_deviceServices(deviceServices)
{
}

bool ViewportCaptureService::BeginCapture(
    ViewportCaptureId id,
    const ViewportCaptureRequest& request,
    const ViewportFrameProducts& products,
    FrameGraph& frameGraph,
    std::uint64_t frameId) noexcept
{
	ViewportCaptureResult result{.FrameId = frameId};
	if (!id)
	{
		result.FailureReason = "Viewport capture identity is invalid";
	}
	else if (request.ExpectedFrameId != 0 && request.ExpectedFrameId != frameId)
	{
		result.FailureReason = "Viewport output belongs to a different frame identity";
	}

	RhiTextureCaptureRequest source{.FrameId = frameId};
	if (!result.FailureReason.empty() || !ResolveSource(products, frameGraph, request.Output, source, result.FailureReason))
	{
		result.Status = ViewportCaptureStatus::Failed;
		m_completedCaptures.push_back(ViewportCaptureCompletion{.Id = id, .Readback = {.Result = std::move(result)}});
		return false;
	}

	RhiCaptureService& captureService = m_deviceServices.GetRenderHardwareInterface().GetCaptureService();

	const RhiCaptureTicket ticket = captureService.BeginTextureReadback(source);

	if (!ticket)
	{
		result.Status = ViewportCaptureStatus::Failed;
		result.FailureReason = "The render device services could not begin viewport readback";
		m_completedCaptures.push_back(ViewportCaptureCompletion{.Id = id, .Readback = {.Result = std::move(result)}});
		return false;
	}

	m_pendingCaptures.push_back(PendingCapture{.Id = id, .Ticket = ticket});
	return true;
}

void ViewportCaptureService::Poll() noexcept
{
	RhiCaptureService& captureService = m_deviceServices.GetRenderHardwareInterface().GetCaptureService();
	for (std::size_t index = 0; index < m_pendingCaptures.size();)
	{
		PendingCapture& pending = m_pendingCaptures[index];
		RhiCaptureReadback rhiReadback;
		if (!captureService.TryTakeTextureReadback(pending.Ticket, rhiReadback))
		{
			++index;
			continue;
		}

		m_completedCaptures.push_back(
		    ViewportCaptureCompletion{
		        .Id = pending.Id,
		        .Readback = {
		            .Result =
		                ViewportCaptureResult{
		                    .Status = rhiReadback.Result.Status == ERhiCaptureStatus::Succeeded ? ViewportCaptureStatus::Succeeded : ViewportCaptureStatus::Failed,
		                    .FrameId = rhiReadback.Result.FrameId,
		                    .FailureReason = rhiReadback.Result.FailureReason},
		            .Pixels = std::move(rhiReadback.Pixels),
		            .Width = rhiReadback.Width,
		            .Height = rhiReadback.Height,
		            .RowPitch = rhiReadback.RowPitch,
		            .Format = rhiReadback.Format}});

		m_pendingCaptures.erase(m_pendingCaptures.begin() + index);
	}
}

std::vector<ViewportCaptureCompletion> ViewportCaptureService::TakeCompletedCaptures()
{
	return std::exchange(m_completedCaptures, std::vector<ViewportCaptureCompletion>{});
}
