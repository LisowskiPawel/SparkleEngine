#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"
#include "Viewport/ViewportCaptureCompletion.h"

#include <cstdint>
#include <string>
#include <vector>

class FrameGraph;
class RenderDeviceServices;
struct ViewportFrameProducts;

class ViewportCaptureService final
{
public:
	explicit ViewportCaptureService(RenderDeviceServices& deviceServices) noexcept;

	bool BeginCapture(
	    ViewportCaptureId id,
	    const ViewportCaptureRequest& request,
	    const ViewportFrameProducts& products,
	    FrameGraph& frameGraph,
	    std::uint64_t frameId) noexcept;
	void Poll() noexcept;
	std::vector<ViewportCaptureCompletion> TakeCompletedCaptures();

private:
	static bool ResolveSource(const ViewportFrameProducts& products, FrameGraph& frameGraph, RenderOutputFlags output, RhiTextureCaptureRequest& source, std::string& failureReason);

	struct PendingCapture final
	{
		ViewportCaptureId Id;
		RhiCaptureTicket Ticket;
	};

	RenderDeviceServices& m_deviceServices;
	std::vector<PendingCapture> m_pendingCaptures;
	std::vector<ViewportCaptureCompletion> m_completedCaptures;
};
