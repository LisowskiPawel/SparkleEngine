#include "Viewport/ViewportCaptureService.h"

#include "Viewport/ViewportFrameProducts.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

static RhiTextureCaptureRequest ResolveSource(const ViewportFrameProducts& products, FrameGraph& frameGraph, RenderOutputFlags output, std::uint64_t frameId)
{
	const auto texture = products.FindTexture(output);
	if (!texture.IsValid())
	{
		return {};
	}
	const auto resource = frameGraph.ResolveResource(texture);
	if (!resource)
	{
		return {};
	}
	const auto extent = output == RenderOutputFlags::FinalColorLdr ? products.OutputExtent : products.RenderExtent;
	return {
		.Resource = resource,
		.Width = extent.Width,
		.Height = extent.Height,
		.SourceFormat = frameGraph.GetTextureFormat(texture),
		.SourceState = frameGraph.GetTrackedResourceState(texture.GetResourceHandle()),
		.FrameId = frameId
	};
}

ViewportCaptureService::ViewportCaptureService(RenderDeviceServices& deviceServices) noexcept :
	m_deviceServices(deviceServices)
{
}

void ViewportCaptureService::BeginCapture(ViewportCaptureId id, const ViewportCaptureRequest& request, const ViewportFrameProducts& products, FrameGraph& frameGraph, std::uint64_t frameId) noexcept
{
	const auto fail = [&](const char* reason)
	{
		m_completedCaptures.push_back({.Id = id, .Readback = {.Result = {.FrameId = frameId, .FailureReason = reason}}});
	};

	if (request.ExpectedFrameId != 0 && request.ExpectedFrameId != frameId)
	{
		fail("Viewport output belongs to a different frame identity");
		return;
	}

	const auto source = ResolveSource(products, frameGraph, request.Output, frameId);
	if (!source.Resource)
	{
		fail("Viewport output is not available");
		return;
	}

	const auto ticket = m_deviceServices.GetRenderHardwareInterface().GetCaptureService().BeginTextureReadback(source);
	if (ticket)
	{
		m_pendingCaptures.push_back({.Id = id, .Ticket = ticket});
	}
	else
	{
		fail("The render device could not begin viewport readback");
	}
}

std::vector<ViewportCaptureCompletion> ViewportCaptureService::TakeCompletedCaptures()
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

		m_completedCaptures.push_back({.Id = pending.Id, .Readback = std::move(rhiReadback)});

		m_pendingCaptures.erase(m_pendingCaptures.begin() + index);
	}

	return std::exchange(m_completedCaptures, std::vector<ViewportCaptureCompletion>{});
}
