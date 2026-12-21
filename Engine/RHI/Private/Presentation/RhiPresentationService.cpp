#include "Presentation/RhiPresentationService.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_presentationLogger, "RHI.Presentation");

void RhiPresentationService::BeginPresentRenderPass(RhiClearColorView clearColor) noexcept
{
	if (m_bRendering)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering began while another present render pass was active.");
	}
	m_bRendering = true;
	RecordBeginPresentPass(clearColor);
}

void RhiPresentationService::EndPresentRenderPass() noexcept
{
	if (!m_bRendering)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering ended without a matching begin.");
	}
	RecordEndPresentPass();
	m_bRendering = false;
}
