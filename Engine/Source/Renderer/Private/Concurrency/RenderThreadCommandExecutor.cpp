// Carries out the game thread's commands on the render thread and owns everything that lives only there.

#include "Concurrency/RenderThreadCommandExecutor.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Console/CVarControl.h"
#include "Frame/FramePipeline.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "Viewport/ViewportFrameProducts.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif
#include "Platform/Public/Threading/TaskLanes.h"

RenderThreadCommandExecutor::RenderThreadCommandExecutor(Window& window, const RhiDeviceDesc& deviceLaunch, const TaskLanes& tasks, bool bUiRenderPackets) :
	m_tasks(tasks)
{
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	m_externalCapture = deviceLaunch.ExternalCapture;
	#endif
	enki::TaskScheduler* const frameScheduler = m_tasks.GetFrameCritical();
	if (frameScheduler)
	{
		// The render thread waits on frame-critical tasks through the lane's one external slot.
		m_bRegisteredOnFrameLane = frameScheduler->RegisterExternalTaskThread();
		if (!m_bRegisteredOnFrameLane)
		{
			throw Diagnostics::Error("The render thread could not register on the frame-critical task lane.");
		}
	}

	try
	{
		m_deviceResources = RhiDeviceResources::Create(window, deviceLaunch);
		m_pipelineStateCache = std::make_unique<PipelineStateCache>(*m_deviceResources);
		m_pipeline = std::make_unique<FramePipeline>(*m_deviceResources, *m_pipelineStateCache, m_tasks, bUiRenderPackets);
	}
	catch (...)
	{
		Shutdown();
		throw;
	}
}

RenderThreadCommandExecutor::~RenderThreadCommandExecutor() noexcept
{
	m_owner.AssertAccess();
	Shutdown();
}

void RenderThreadCommandExecutor::Shutdown() noexcept
{
	if (m_deviceResources)
	{
		m_deviceResources->SettleForShutdown();
	}
	if (m_bRegisteredOnFrameLane)
	{
		m_tasks.GetFrameCritical()->DeRegisterExternalTaskThread();
		m_bRegisteredOnFrameLane = false;
	}
	m_pipeline.reset();
	m_pipelineStateCache.reset();
	m_deviceResources.reset();
}

void RenderThreadCommandExecutor::Execute(RenderThreadCommand threadCommand)
{
	m_owner.AssertAccess();
	std::visit([this](auto& command) { Execute(command); }, threadCommand);
}

void RenderThreadCommandExecutor::Execute(RenderFrameCommand& command) noexcept
{
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		const std::uint64_t generation = command.Submission.Scene.Structural.bResetScene ? 0 : m_pipeline->GetViewportRequestGeneration();
		m_externalCapture->InvalidateTarget(generation);
	}
	#endif
	m_pipeline->OnRender(std::move(command.Submission), command.UnscaledDelta, command.Ui);
}

void RenderThreadCommandExecutor::Execute(RenderResizeCommand& command)
{
	m_pipeline->RequestResize(command.Extent, command.bMinimized);
}

void RenderThreadCommandExecutor::Execute(RenderViewportCommand& command)
{
	m_pipeline->SubmitViewportRenderRequest(std::move(command.Request));
}

void RenderThreadCommandExecutor::Execute(RenderCaptureCommand& command)
{
	m_pipeline->BeginViewportCapture(std::move(command.Completion));
}

void RenderThreadCommandExecutor::Execute(RenderCVarCommand& command)
{
	command.Completion.set_value(ExecuteCVarControl(command.Request));
}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
void RenderThreadCommandExecutor::Execute(RenderExternalCaptureCommand& command)
{
	if (m_externalCapture)
	{
		const ViewportFrameProducts& products = m_pipeline->GetViewportFrameProducts();
		m_externalCapture->Arm(command.RequestId, products.FinalColorLdr.IsValid() ? products.Generation : 0);
	}
}
#endif

void RenderThreadCommandExecutor::Execute(RenderReloadShadersCommand& command) noexcept
{
	try
	{
		m_pipelineStateCache->ReloadShaders();
		command.Completion.set_value();
	}
	catch (const Diagnostics::Error&)
	{
		command.Completion.set_exception(std::current_exception());
	}
}

ViewportPresentationSnapshot RenderThreadCommandExecutor::GetViewportPresentation() const
{
	m_owner.AssertAccess();
	const ViewportFrameProducts& products = m_pipeline->GetViewportFrameProducts();
	return {.Generation = products.Generation, .Extent = products.FinalColorLdr.IsValid() ? products.OutputExtent : RenderViewportExtent{}, .Texture = m_pipeline->GetViewportPresentationTexture()};
}

void RenderThreadCommandExecutor::CompleteViewportCapture()
{
	m_owner.AssertAccess();
	m_pipeline->CompleteViewportCapture();
}
