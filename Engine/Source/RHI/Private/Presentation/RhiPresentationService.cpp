#include "RHI/Public/Presentation/RhiPresentationService.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_presentationLogger, "RHI.Presentation");

void RhiPresentationService::BeginPresentRenderPass(RenderCommandList& commandList, RhiClearColorView clearColor) noexcept
{
	if (m_recordingList != nullptr)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering began while another present render pass was active.");
	}
	if (commandList.GetBackendApi() != m_api || commandList.GetQueueType() != ERhiQueueType::Graphics)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering requires a graphics command list from this backend.");
	}
	m_recordingList = &commandList;
	RecordBeginPresentPass(commandList, clearColor);
}

void RhiPresentationService::EndPresentRenderPass() noexcept
{
	if (m_recordingList == nullptr)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering ended without a matching begin.");
	}
	RecordEndPresentPass(*m_recordingList);
	m_recordingList = nullptr;
}
