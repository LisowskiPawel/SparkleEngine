#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Concurrency/Coordinator/RendererExecutionContext.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Viewport/ViewportFrameProducts.h"

#include <utility>

ViewportPresentationSnapshot RenderCoordinator::GetViewportPresentation() const
{
	m_producerOwner.AssertAccess();
	std::lock_guard lock(m_readStateMutex);
	return m_publishedViewportPresentation;
}

std::future<RhiCaptureReadback> RenderCoordinator::RequestViewportCapture()
{
	m_producerOwner.AssertAccess();
	std::promise<RhiCaptureReadback> completion;
	auto result = completion.get_future();
	const auto admission = TrySubmitControl(RenderCaptureCommand{std::move(completion)});
	if (admission != RenderThreadCommandAdmission::Accepted)
	{
		const char* reason = admission == RenderThreadCommandAdmission::Full ? "Render request capacity is full." : "Render owner is closed.";
		throw Diagnostics::Error(reason);
	}
	return result;
}

void RenderCoordinator::PublishReadState(RendererExecutionContext& context)
{
	{
		std::lock_guard lock(m_readStateMutex);
		const ViewportFrameProducts& products = context.GetViewportFrameProducts();
		m_publishedViewportPresentation = ViewportPresentationSnapshot{
		    .Generation = products.Generation,
		    .Extent = products.FinalColorLdr.IsValid() ? products.OutputExtent : RenderViewportExtent{},
		    .Texture = context.GetViewportPresentationTexture()};
	}
	context.CompleteViewportCapture();
	m_shaderGeneration.store(context.GetShaderGeneration(), std::memory_order_release);
}
