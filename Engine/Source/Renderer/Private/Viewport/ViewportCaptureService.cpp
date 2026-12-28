// Answers a request for the viewport's final image by reading it back from the GPU.

#include "Viewport/ViewportCaptureService.h"

#include "Viewport/ViewportFrameProducts.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/DynamicRhi.h"

#include <utility>

static RhiTextureReadbackRequest ResolveSource(const ViewportFrameProducts& products, std::uint64_t frameId)
{
	const PooledResourceRef& texture = products.FinalColorLdr;
	if (!texture)
	{
		return {};
	}
	return {
		.Resource = texture->GetResource(),
		.Width = products.OutputExtent.Width,
		.Height = products.OutputExtent.Height,
		.SourceFormat = texture->GetDesc().Texture.Format,
		.SourceState = texture->GetState(),
		.FrameId = frameId};
}

ViewportCaptureService::ViewportCaptureService(RhiDeviceResources& deviceResources) noexcept :
	m_deviceResources(deviceResources)
{
}

void ViewportCaptureService::BeginCapture(std::promise<RhiTextureReadbackResult> completion, const ViewportFrameProducts& products, std::uint64_t frameId)
{
	const auto fail = [&](const char* reason)
	{
		completion.set_value(RhiTextureReadbackResult{.FrameId = frameId, .FailureReason = reason});
	};

	if (m_pendingCapture)
	{
		fail("Viewport capture is already in progress");
		return;
	}

	const RhiTextureReadbackRequest source = ResolveSource(products, frameId);
	if (!source.Resource)
	{
		fail("Viewport output is not available");
		return;
	}

	std::unique_ptr<RhiTextureReadback> readback = m_deviceResources.GetDynamicRhi().GetReadbackService().BeginTextureReadback(source);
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
	RhiTextureReadbackResult readback;
	if (m_pendingCapture && m_pendingCapture->Readback->TryTake(readback))
	{
		auto completion = std::move(m_pendingCapture->Completion);
		m_pendingCapture.reset();
		completion.set_value(std::move(readback));
	}
}
