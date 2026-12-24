#pragma once

#include "Game/CameraInputIntentCollector.h"
#include "Platform/Public/Input/InputSystem.h"
#include "Platform/Public/Window/Window.h"

#include <chrono>
#include <cstdint>
#include <memory>

class GameWorld;
class Renderer;
class LevelSession;

namespace enki
{
	class TaskScheduler;
}

class EditorApplication;
struct RenderViewCameraData;
struct RendererGraphicsLaunch;

class SPARKLE_APPLICATION_API GameApplication final
{
public:
	explicit GameApplication(const char* windowTitle);
	~GameApplication();

private:
	friend class EditorApplication;
	friend SPARKLE_APPLICATION_API int RunGameApplication();

	void InitializeExecution();
	std::unique_ptr<Renderer> CreateRenderer(RendererGraphicsLaunch graphics, bool bUiRenderPackets);
	bool BeginFrame();
	void UpdateFrame(Renderer& renderer, const CameraInputIntent& cameraIntent, const RenderViewCameraData* renderCamera = nullptr);

	std::chrono::steady_clock::time_point m_lastFrameTime = std::chrono::steady_clock::now();
	std::chrono::duration<double> m_frameDelta{};
	std::uint64_t m_frameId = 0;
	Window m_window;
	InputSystem m_inputSystem;
	CameraInputIntentCollector m_cameraInput{m_inputSystem};
	std::unique_ptr<enki::TaskScheduler> m_frameScheduler;
	std::unique_ptr<enki::TaskScheduler> m_backgroundScheduler;
	std::unique_ptr<enki::TaskScheduler> m_ioScheduler;
	// Level work settles before the scheduler workers are destroyed.
	std::unique_ptr<GameWorld> m_gameWorld;
	std::unique_ptr<LevelSession> m_levelSession;
};
