#include "Concurrency/Coordinator/RendererExecutionContext.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Console/CVarControl.h"
#include "Frame/FramePipeline.h"
#include "Pipeline/RenderPassRuntimeCache.h"
#include "Viewport/ViewportFrameProducts.h"
#include <TaskScheduler.h>
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif
#include "Renderer/Public/Concurrency/RendererExecutionConfig.h"
#include "Settings/EngineRenderingSettingsControls.h"

RendererExecutionContext::RendererExecutionContext(Window& window, const RhiDeviceLaunch& deviceLaunch, const RendererExecutionConfig& executionConfig)
{
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	m_externalCapture = deviceLaunch.ExternalCapture;
	#endif
	enki::TaskScheduler* const frameScheduler = executionConfig.FrameScheduler;
	if (frameScheduler)
	{
		if (!frameScheduler->RegisterExternalTaskThread())
		{
			throw Diagnostics::Error("Render coordinator could not acquire its native frame registration.");
		}
		m_registeredFrameScheduler = frameScheduler;
	}

	try
	{
		m_deviceServices = RenderDeviceServices::Create(window, deviceLaunch);
		m_renderPassRuntimeCache = std::make_unique<RenderPassRuntimeCache>(*m_deviceServices);
		m_pipeline = std::make_unique<FramePipeline>(
			window,
			*m_deviceServices,
			*m_renderPassRuntimeCache,
			executionConfig.IoScheduler,
			executionConfig.BackgroundScheduler,
			frameScheduler,
			executionConfig.bEnableUiRenderPackets);
	}
	catch (...)
	{
		Shutdown();
		throw;
	}
}

RendererExecutionContext::~RendererExecutionContext() noexcept
{
	m_owner.AssertAccess();
	Shutdown();
}

void RendererExecutionContext::Shutdown() noexcept
{
	if (m_deviceServices)
	{
		m_deviceServices->SettleForShutdown();
	}
	if (m_registeredFrameScheduler)
	{
		m_registeredFrameScheduler->DeRegisterExternalTaskThread();
	}
	m_pipeline.reset();
	m_renderPassRuntimeCache.reset();
	m_deviceServices.reset();
}

void RendererExecutionContext::ExecuteFrame(RenderFrameCommand& frame) noexcept
{
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		const auto generation = frame.Submission.Scene.Structural.bResetScene ? 0 : m_pipeline->GetViewportRequestGeneration();
		m_externalCapture->InvalidateTarget(generation);
	}
	#endif
	m_pipeline->OnRender(std::move(frame.Submission), frame.UnscaledDelta, frame.Ui);
}

void RendererExecutionContext::Execute(RenderThreadCommand threadCommand)
{
	m_owner.AssertAccess();

	std::visit(
		[this](auto& command)
		{
			using TCommand = std::decay_t<decltype(command)>;
			if constexpr (std::is_same_v<TCommand, RenderFrameCommand>)
			{
				ExecuteFrame(command);
			}
			else if constexpr (std::is_same_v<TCommand, RenderResizeCommand>)
			{
				m_pipeline->RequestResize(command.Extent, command.bMinimized);
			}
			else if constexpr (std::is_same_v<TCommand, RenderViewportCommand>)
			{
				m_pipeline->SubmitViewportRenderRequest(std::move(command.Request));
			}
			else if constexpr (std::is_same_v<TCommand, RenderReloadShadersCommand>)
			{
				ReloadShaders(command);
			}
			else if constexpr (std::is_same_v<TCommand, RenderCaptureCommand>)
			{
				m_pipeline->BeginViewportCapture(std::move(command.Completion));
			}
			else if constexpr (std::is_same_v<TCommand, RenderSettingsChangedCommand>)
			{
				ApplyEngineRenderingSettings(command.Settings);
			}
			else if constexpr (std::is_same_v<TCommand, RenderCVarCommand>)
			{
				command.Completion.set_value(ExecuteCVarControl(command.Request));
			}
			else if constexpr (std::is_same_v<TCommand, RenderSettingsCaptureCommand>)
			{
				command.Completion.set_value(CaptureEngineRenderingSettings());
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
		threadCommand);
}

void RendererExecutionContext::ReloadShaders(RenderReloadShadersCommand& command) noexcept
{
	try
	{
		m_renderPassRuntimeCache->ReloadShaders();
		command.Completion.set_value();
	}
	catch (const Diagnostics::Error&)
	{
		command.Completion.set_exception(std::current_exception());
	}
}

ViewportPresentationSnapshot RendererExecutionContext::GetViewportPresentation() const
{
	m_owner.AssertAccess();
	const ViewportFrameProducts& products = m_pipeline->GetViewportFrameProducts();
	return {
		.Generation = products.Generation,
		.Extent = products.FinalColorLdr.IsValid() ? products.OutputExtent : RenderViewportExtent{},
		.Texture = m_pipeline->GetViewportPresentationTexture()
	};
}

void RendererExecutionContext::CompleteViewportCapture()
{
	m_owner.AssertAccess();
	m_pipeline->CompleteViewportCapture();
}

std::uint64_t RendererExecutionContext::GetShaderGeneration() const noexcept
{
	m_owner.AssertAccess();
	return m_renderPassRuntimeCache->GetShaderGeneration();
}
