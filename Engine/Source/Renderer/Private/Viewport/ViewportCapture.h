// Answers a request for the viewport's final image by reading it back from the GPU.

#pragma once

#include "RHI/Public/Readback/RhiTextureReadback.h"

#include <cstdint>
#include <future>
#include <optional>

class RhiDeviceResources;
struct ViewportFrameProducts;

class ViewportCapture final
{
public:
	explicit ViewportCapture(RhiDeviceResources& deviceResources) noexcept;

	void BeginCapture(std::promise<RhiTextureReadbackResult> completion, const ViewportFrameProducts& products, std::uint64_t frameId);
	void CompleteCapture();

private:
	struct PendingCapture final
	{
		std::promise<RhiTextureReadbackResult> Completion;
		std::unique_ptr<RhiTextureReadback> Readback;
	};

	RhiDeviceResources& m_deviceResources;
	std::optional<PendingCapture> m_pendingCapture;
};
