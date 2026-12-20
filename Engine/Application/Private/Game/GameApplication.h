#pragma once

#include "ApplicationAPI.h"

#include <memory>
#include <stop_token>

class Timer;
class Window;
class InputSystem;
class GameWorld;
class Renderer;
class LevelSession;

namespace enki
{
	class TaskScheduler;
}

class CameraInputIntentCollector;
class EditorApplication;
struct CameraInputIntent;
struct RenderViewCameraData;

class SPARKLE_APPLICATION_API GameApplication final
{
public:
	GameApplication();
	~GameApplication();
	void Run();

private:
	friend class EditorApplication;

	void Initialize(const char* windowTitle, bool bUiRenderPackets);
	void InitializeExecution();
	void ShutdownExecution() noexcept;
	bool BeginFrame();
	void UpdateFrame(const CameraInputIntent& cameraIntent, const RenderViewCameraData* renderCamera = nullptr);

	std::unique_ptr<Timer> m_timer;
	std::unique_ptr<Window> m_window;
	std::unique_ptr<InputSystem> m_inputSystem;
	std::unique_ptr<GameWorld> m_gameWorld;
	std::unique_ptr<LevelSession> m_levelSession;
	std::unique_ptr<Renderer> m_renderer;
	std::unique_ptr<CameraInputIntentCollector> m_cameraInput;
	std::unique_ptr<enki::TaskScheduler> m_frameScheduler;
	std::unique_ptr<enki::TaskScheduler> m_backgroundScheduler;
	std::unique_ptr<enki::TaskScheduler> m_ioScheduler;
	std::stop_source m_stop{std::nostopstate};
};
