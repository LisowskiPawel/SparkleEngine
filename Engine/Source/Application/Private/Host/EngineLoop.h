// The engine's frame loop: owns the systems every product runs and advances them frame by frame.

#pragma once

#include "Application/Public/ApplicationAPI.h"
#include "GameFramework/Public/Level/LevelSession.h"
#include "GameFramework/Public/TimeOfDay/TimeOfDay.h"
#include "GameFramework/Public/World/GameWorld.h"
#include "Platform/Public/Input/InputSystem.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "Platform/Public/Window/Window.h"

#include <chrono>
#include <cstdint>
#include <memory>

class Renderer;
struct RenderViewCameraData;
struct RendererGraphicsLaunch;

class SPARKLE_APPLICATION_API EngineLoop final
{
public:
	EngineLoop(const char* windowTitle, const RendererGraphicsLaunch& graphics, bool bUiRenderPackets);
	~EngineLoop();

	EngineLoop(const EngineLoop&) = delete;
	EngineLoop& operator=(const EngineLoop&) = delete;

	// False when the window closed while graphics started: there is no renderer and BeginFrame reports the end at once.
	bool IsRunning() const noexcept
	{
		const bool bRunning = m_renderer != nullptr;
		return bRunning;
	}

	// Waits while the window cannot be drawn; returns false once it closes.
	bool BeginFrame();

	// A given viewCamera replaces the world's active camera for this frame.
	void Simulate(const RenderViewCameraData* viewCamera = nullptr);

	void Render();

	float GetDeltaSeconds() const noexcept
	{
		const float deltaSeconds = static_cast<float>(m_frameDelta.count());
		return deltaSeconds;
	}

	Window& GetWindow() noexcept { return m_window; }

	InputSystem& GetInput() noexcept { return m_input; }

	GameWorld& GetWorld() noexcept { return m_world; }

	LevelSession& GetLevels() noexcept { return m_levels; }

	TimeOfDay& GetTimeOfDay() noexcept { return m_timeOfDay; }

	Renderer& GetRenderer() noexcept { return *m_renderer; }

private:
	std::chrono::steady_clock::time_point m_lastFrameTime = std::chrono::steady_clock::now();
	std::chrono::duration<double> m_frameDelta{};
	std::uint64_t m_frameId = 0;

	Window m_window;
	InputSystem m_input;
	TaskLanes m_tasks;
	GameWorld m_world;

	// Declared after the task lanes so level work settles before their workers stop.
	LevelSession m_levels;
	TimeOfDay m_timeOfDay;
	std::unique_ptr<Renderer> m_renderer;
};
