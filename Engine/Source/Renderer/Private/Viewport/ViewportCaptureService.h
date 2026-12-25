// Answers a request for the viewport's final image by reading it back from the GPU.

#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"

#include <cstdint>
#include <future>
#include <optional>

class FrameGraph;
class RhiDeviceResources;
struct ViewportFrameProducts;

class ViewportCaptureService final
{
public:
	explicit ViewportCaptureService(RhiDeviceResources& deviceResources) noexcept;

	void BeginCapture(std::promise<RhiCaptureReadback> completion, const ViewportFrameProducts& products, FrameGraph& frameGraph, std::uint64_t frameId);
	void CompleteCapture();

private:
	struct PendingCapture final
	{
		std::promise<RhiCaptureReadback> Completion;
		std::unique_ptr<RhiTextureReadback> Readback;
	};

	RhiDeviceResources& m_deviceResources;
	std::optional<PendingCapture> m_pendingCapture;
};
