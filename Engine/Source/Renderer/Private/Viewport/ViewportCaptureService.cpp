// Answers a request for the viewport's final image by reading it back from the GPU.

#include "Viewport/ViewportCaptureService.h"

#include "Viewport/ViewportFrameProducts.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/DynamicRhi.h"

#include <utility>

static RhiTextureReadbackRequest ResolveSource(const ViewportFrameProducts& products, std::uint64_t frameId)
{
	const PooledResourceRef& texture = products.FinalColorLdr;
	const bool bHasTexture = static_cast<bool>(texture);
	if (!bHasTexture)
	{
		return {};
	}

	RhiTextureReadbackRequest source = {
		.Resource = texture->GetResource(),
		.Width = products.OutputExtent.Width,
		.Height = products.OutputExtent.Height,
		.SourceFormat = texture->GetDesc().Texture.Format,
		.SourceState = texture->GetState(),
		.FrameId = frameId};
	return source;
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

	const bool bHasPendingCapture = static_cast<bool>(m_pendingCapture);
	if (bHasPendingCapture)
	{
		fail("Viewport capture is already in progress");
		return;
	}

	const RhiTextureReadbackRequest source = ResolveSource(products, frameId);
	const bool bHasResource = static_cast<bool>(source.Resource);
	if (!bHasResource)
	{
		fail("Viewport output is not available");
		return;
	}

	std::unique_ptr<RhiTextureReadback> readback = m_deviceResources.GetDynamicRhi().GetReadbackService().BeginTextureReadback(source);
	const bool bHasReadback = static_cast<bool>(readback);
	if (bHasReadback)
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
	const bool bCaptureReady = m_pendingCapture && m_pendingCapture->Readback->TryTake(readback);
	if (bCaptureReady)
	{
		auto completion = std::move(m_pendingCapture->Completion);
		m_pendingCapture.reset();
		completion.set_value(std::move(readback));
	}
}
