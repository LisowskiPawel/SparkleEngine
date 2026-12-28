// The engine's frame loop: owns the systems every product runs and advances them frame by frame.

#include "Host/EngineLoop.h"

#include "Core/Public/Process/ProcessReadiness.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "Renderer/Public/Renderer.h"
#include "Renderer/Public/RendererGraphicsLaunch.h"

#include <utility>

EngineLoop::EngineLoop(const char* windowTitle, const RendererGraphicsLaunch& graphics, bool bUiRenderPackets) :
	m_window(windowTitle),
	m_world(m_tasks),
	m_levels(m_world, m_tasks)
{
	m_input.SubscribeToWindow(m_window);
	m_levels.OnLevelChanged().Add(Process::SignalParentReadiness);

	m_renderer = Renderer::Create(m_window, graphics, m_tasks, bUiRenderPackets);
}

EngineLoop::~EngineLoop() = default;

bool EngineLoop::BeginFrame()
{
	for (;;)
	{
		m_window.PollEvents();

		const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
		m_frameDelta = now - std::exchange(m_lastFrameTime, now);
		++m_frameId;

		const bool bShouldStop = !m_renderer || m_window.ShouldClose();
		if (bShouldStop)
		{
			return false;
		}

		const bool bDrawable = !m_window.IsMinimized() && m_window.HasValidSize();
		if (bDrawable)
		{
			m_levels.ProcessPendingLevelChange();
			return true;
		}

		m_window.WaitForEvent();

		// No time passes for the world while there is nothing to draw on.
		m_lastFrameTime = std::chrono::steady_clock::now();
	}
}

void EngineLoop::Simulate(const RenderViewCameraData* viewCamera)
{
	m_renderer->BeginSimulationFrame(m_frameId);
	m_timeOfDay.Update(m_world);
	const auto deltaSeconds = GetDeltaSeconds();
	m_world.Update(deltaSeconds);
	m_renderer->EndSimulationFrame(m_frameId);

	RenderFrameSubmission submission = m_world.ExtractRenderFrameSubmission(m_frameId);
	const bool bHasViewCamera = static_cast<bool>(viewCamera);
	if (bHasViewCamera)
	{
		submission.Camera = *viewCamera;
	}

	m_renderer->SubmitRenderFrame(std::move(submission), m_frameDelta);
}

void EngineLoop::Render()
{
	m_renderer->OnRender();
}
