#include "Viewport/ViewportCaptureService.h"

#include "Viewport/ViewportFrameProducts.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <utility>

static RhiTextureCaptureRequest ResolveSource(const ViewportFrameProducts& products, FrameGraph& frameGraph, std::uint64_t frameId)
{
	const auto texture = products.FinalColorLdr;
	if (!texture.IsValid())
	{
		return {};
	}
	const auto resource = frameGraph.ResolveResource(texture);
	if (!resource)
	{
		return {};
	}
	return {
	    .Resource = resource,
	    .Width = products.OutputExtent.Width,
	    .Height = products.OutputExtent.Height,
	    .SourceFormat = frameGraph.GetTextureFormat(texture),
	    .SourceState = frameGraph.GetTrackedResourceState(texture.GetResourceHandle()),
	    .FrameId = frameId};
}

ViewportCaptureService::ViewportCaptureService(RenderDeviceServices& deviceServices) noexcept :
    m_deviceServices(deviceServices)
{
}

void ViewportCaptureService::BeginCapture(std::promise<RhiCaptureReadback> completion, const ViewportFrameProducts& products, FrameGraph& frameGraph, std::uint64_t frameId)
{
	const auto fail = [&](const char* reason)
	{
		completion.set_value(RhiCaptureReadback{.Result = {.FrameId = frameId, .FailureReason = reason}});
	};

	if (m_pendingCapture)
	{
		fail("Viewport capture is already in progress");
		return;
	}

	const auto source = ResolveSource(products, frameGraph, frameId);
	if (!source.Resource)
	{
		fail("Viewport output is not available");
		return;
	}

	auto readback = m_deviceServices.GetRenderHardwareInterface().GetCaptureService().BeginTextureReadback(source);
	if (readback)
	{
		m_pendingCapture.emplace(std::move(completion), std::move(readback));
	}
	else
	{
		fail("The render device could not begin viewport readback");
	}
}

void ViewportCaptureService::CompleteCapture()
{
	RhiCaptureReadback readback;
	if (m_pendingCapture && m_pendingCapture->Readback->TryTake(readback))
	{
		auto completion = std::move(m_pendingCapture->Completion);
		m_pendingCapture.reset();
		completion.set_value(std::move(readback));
	}
}
