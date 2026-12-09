#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Concurrency/Coordinator/RendererExecutionContext.h"
#include "Viewport/ViewportFrameProducts.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderCoordinatorLogger, "Renderer.Coordinator");

ViewportPresentationSnapshot RenderCoordinator::GetViewportPresentation() const
{
	m_producerOwner.AssertAccess();
	std::lock_guard lock(m_readStateMutex);
	return m_publishedViewportPresentation;
}

ViewportCaptureAdmission RenderCoordinator::RequestViewportCapture(ViewportCaptureRequest request)
{
	m_producerOwner.AssertAccess();
	// Commit the accepted ID before the render thread can publish its completion.
	std::lock_guard lock(m_readStateMutex);

	const auto slot = std::find_if(m_outstandingViewportCaptures.begin(), m_outstandingViewportCaptures.end(), [](ViewportCaptureId candidate) { return !candidate; });

	if (slot == m_outstandingViewportCaptures.end())
	{
		return {.Status = ViewportCaptureAdmissionStatus::Full};
	}
	if (m_nextViewportCaptureId == 0)
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Viewport capture identity exhausted.");
	}
	const ViewportCaptureId id{m_nextViewportCaptureId};
	const RenderThreadCommandAdmission admission = TrySubmitControl(RenderCaptureCommand{id, std::move(request)});

	if (admission == RenderThreadCommandAdmission::Full)
	{
		return {.Status = ViewportCaptureAdmissionStatus::Full};
	}
	if (admission == RenderThreadCommandAdmission::Closed)
	{
		return {.Status = ViewportCaptureAdmissionStatus::Closed};
	}
	*slot = id;
	++m_nextViewportCaptureId;
	return {.Status = ViewportCaptureAdmissionStatus::Accepted, .Id = id};
}

bool RenderCoordinator::TryTakeViewportCapture(ViewportCaptureId id, ViewportCaptureReadback& readback)
{
	m_producerOwner.AssertAccess();
	if (!id)
	{
		return false;
	}
	std::lock_guard lock(m_readStateMutex);

	const auto completion = std::find_if(
	    m_publishedViewportCaptures.begin(),
	    m_publishedViewportCaptures.end(),
	    [id](const ViewportCaptureCompletion& candidate) { return candidate.Id.Value == id.Value; });

	if (completion == m_publishedViewportCaptures.end())
	{
		return false;
	}
	readback = std::move(completion->Readback);
	m_publishedViewportCaptures.erase(completion);

	const auto slot = std::find_if(m_outstandingViewportCaptures.begin(), m_outstandingViewportCaptures.end(), [id](ViewportCaptureId candidate) { return candidate.Value == id.Value; });

	if (slot == m_outstandingViewportCaptures.end())
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Viewport completion has no outstanding capture owner.");
	}
	*slot = {};
	return true;
}

void RenderCoordinator::FailOutstandingViewportCaptures() noexcept
{
	std::lock_guard lock(m_readStateMutex);
	for (ViewportCaptureId id : m_outstandingViewportCaptures)
	{
		const bool bDuplicateCaptureCompletion = !id
		    || std::any_of(m_publishedViewportCaptures.begin(), m_publishedViewportCaptures.end(), [id](const ViewportCaptureCompletion& completion) { return completion.Id.Value == id.Value; });

		if (bDuplicateCaptureCompletion)
		{
			continue;
		}

		m_publishedViewportCaptures.push_back(
		    ViewportCaptureCompletion{.Id = id, .Readback = {.Result = {.Status = ViewportCaptureStatus::Failed, .FailureReason = "Render owner stopped before viewport readback completed"}}});
	}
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

		std::vector<ViewportCaptureCompletion> captures = context.TakeCompletedViewportCaptures();
		for (ViewportCaptureCompletion& capture : captures)
		{
			m_publishedViewportCaptures.push_back(std::move(capture));
		}
	}
	m_shaderGeneration.store(context.GetShaderGeneration(), std::memory_order_release);
}
