#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"

#include <cstdint>
#include <future>
#include <optional>

class FrameGraph;
class RenderDeviceServices;
struct ViewportFrameProducts;

class ViewportCaptureService final
{
public:
	explicit ViewportCaptureService(RenderDeviceServices& deviceServices) noexcept;

	void BeginCapture(std::promise<RhiCaptureReadback> completion, const ViewportFrameProducts& products, FrameGraph& frameGraph, std::uint64_t frameId);
	void CompleteCapture();

private:
	struct PendingCapture final
	{
		std::promise<RhiCaptureReadback> Completion;
		std::unique_ptr<RhiTextureReadback> Readback;
	};

	RenderDeviceServices& m_deviceServices;
	std::optional<PendingCapture> m_pendingCapture;
};
