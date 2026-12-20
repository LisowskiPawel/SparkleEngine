#include "Concurrency/Coordinator/RendererExecutionContext.h"

#include "Concurrency/FrameQueue/RenderExecutionRequest.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Console/CVarRegistry.h"
#include "Frame/FramePipeline.h"
#include "Viewport/ViewportFrameProducts.h"
#include <TaskScheduler_c.h>
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif
#include "Host/RendererHost.h"
#include "Renderer/Public/Concurrency/RendererExecutionConfig.h"
#include "Settings/EngineRenderingSettingsControls.h"

RendererExecutionContext::RendererExecutionContext(Window& window, const RhiDeviceLaunch& deviceLaunch, const RendererExecutionConfig& executionConfig)
{
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	m_externalCapture = deviceLaunch.ExternalCapture;
	#endif
	enkiTaskScheduler* const frameScheduler = executionConfig.FrameScheduler;
	if (frameScheduler)
	{
		if (!enkiRegisterExternalTaskThread(frameScheduler))
		{
			throw Diagnostics::Error("Render coordinator could not acquire its native frame registration.");
		}
		m_externalFrameScheduler = frameScheduler;
	}

	try
	{
		m_rendererHost = std::make_unique<RendererHost>(window, deviceLaunch);
		m_pipeline = m_rendererHost->CreateFramePipeline(executionConfig.IoScheduler, executionConfig.BackgroundScheduler, frameScheduler, executionConfig.bEnableUiRenderPackets);
	}
	catch (...)
	{
		if (m_rendererHost)
		{
			m_rendererHost->SettleForShutdown();
		}
		if (m_externalFrameScheduler)
		{
			enkiDeRegisterExternalTaskThread(m_externalFrameScheduler);
			m_externalFrameScheduler = nullptr;
		}
		m_pipeline.reset();
		m_rendererHost.reset();
		throw;
	}
}

RendererExecutionContext::~RendererExecutionContext() noexcept
{
	m_owner.AssertAccess();
	m_rendererHost->SettleForShutdown();
	if (m_externalFrameScheduler)
	{
		enkiDeRegisterExternalTaskThread(m_externalFrameScheduler);
		m_externalFrameScheduler = nullptr;
	}
	m_pipeline.reset();
	m_rendererHost.reset();
}

void RendererExecutionContext::ExecuteFrame(RenderExecutionRequest request) noexcept
{
	m_owner.AssertAccess();
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		const auto generation = request.Submission.Scene.Structural.bResetScene ? 0 : m_pipeline->GetViewportRequestGeneration();
		m_externalCapture->InvalidateTarget(generation);
	}
	#endif
	m_pipeline->OnRender(std::move(request.Submission), request.UnscaledDelta, request.Ui);
}

void RendererExecutionContext::ExecuteControl(RendererExecutionControl control) noexcept
{
	m_owner.AssertAccess();

	std::visit(
		[this](auto& command)
		{
			using TCommand = std::decay_t<decltype(command)>;
			if constexpr (std::is_same_v<TCommand, RenderResizeCommand>)
			{
				m_pipeline->RequestResize(command.Extent, command.bMinimized);
			}
			else if constexpr (std::is_same_v<TCommand, RenderViewportCommand>)
			{
				m_pipeline->SubmitViewportRenderRequest(std::move(command.Request));
			}
			else if constexpr (std::is_same_v<TCommand, RenderReloadShadersCommand>)
			{
				CompleteShaderReload(command);
			}
			else if constexpr (std::is_same_v<TCommand, RenderMemoryDiagnosticsCommand>)
			{
				CompleteMemoryDiagnostics(command);
			}
			else if constexpr (std::is_same_v<TCommand, RenderCaptureCommand>)
			{
				m_pipeline->BeginViewportCapture(command.Id, command.Request);
			}
			else if constexpr (std::is_same_v<TCommand, RenderSettingsChangedCommand>)
			{
				ApplyEngineRenderingSettings(command.Settings);
			}
			else if constexpr (std::is_same_v<TCommand, RenderCVarCommand>)
			{
				CVarControlResult result = ExecuteCVarControl(ConsoleVariableRegistry::Get(), std::move(command.Request));
				command.Completion->Complete(std::move(result));
			}
			else if constexpr (std::is_same_v<TCommand, RenderSettingsCaptureCommand>)
			{
				command.Completion->Complete(CaptureEngineRenderingSettings());
			}
			#if SPARKLE_WITH_EXTERNAL_CAPTURE
			else if constexpr (std::is_same_v<TCommand, RenderExternalCaptureCommand>)
			{
				if (m_externalCapture)
				{
					const auto& products = m_pipeline->GetViewportFrameProducts();
					m_externalCapture->Arm(command.RequestId, products.FinalColorLdr.IsValid() ? products.Generation : 0);
				}
			}
			#endif
		},
		control);
}

void RendererExecutionContext::CompleteShaderReload(const RenderReloadShadersCommand& command) noexcept
{
	try
	{
		m_rendererHost->ReloadShaders();
		command.Completion->Complete(std::monostate{});
	}
	catch (const Diagnostics::Error& error)
	{
		command.Completion->Complete(RenderControlError{error.what()});
	}
}

const ViewportFrameProducts& RendererExecutionContext::GetViewportFrameProducts() const noexcept
{
	m_owner.AssertAccess();
	return m_pipeline->GetViewportFrameProducts();
}

UiTextureHandle RendererExecutionContext::GetViewportPresentationTexture() const noexcept
{
	m_owner.AssertAccess();
	return m_pipeline->GetViewportPresentationTexture();
}

std::vector<ViewportCaptureCompletion> RendererExecutionContext::TakeCompletedViewportCaptures()
{
	m_owner.AssertAccess();
	return m_pipeline->TakeCompletedViewportCaptures();
}

std::uint64_t RendererExecutionContext::GetShaderGeneration() const noexcept
{
	m_owner.AssertAccess();
	return m_rendererHost->GetShaderGeneration();
}

void RendererExecutionContext::CompleteMemoryDiagnostics(const RenderMemoryDiagnosticsCommand& command)
{
	command.Completion->Complete(m_rendererHost->CaptureMemoryDiagnostics());
}
