#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"
#include "Viewport/ViewportCaptureCompletion.h"

#include <cstdint>
#include <vector>

class FrameGraph;
class RenderDeviceServices;
struct ViewportFrameProducts;

class ViewportCaptureService final
{
public:
	explicit ViewportCaptureService(RenderDeviceServices& deviceServices) noexcept;

	void BeginCapture(ViewportCaptureId id, const ViewportCaptureRequest& request, const ViewportFrameProducts& products, FrameGraph& frameGraph, std::uint64_t frameId) noexcept;
	std::vector<ViewportCaptureCompletion> TakeCompletedCaptures();

private:
	struct PendingCapture final
	{
		ViewportCaptureId Id;
		std::unique_ptr<RhiTextureReadback> Readback;
	};

	RenderDeviceServices& m_deviceServices;
	std::vector<PendingCapture> m_pendingCaptures;
	std::vector<ViewportCaptureCompletion> m_completedCaptures;
};
