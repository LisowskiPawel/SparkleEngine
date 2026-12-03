#pragma once

#include <cstdint>

class LevelSession;
class Window;

enum class MainMenuAction : std::uint8_t
{
	None,
	CaptureViewport,
	CompileShaders,
	CompileShaderSymbols,
	ReloadShaders,
	OpenConsole,
	OpenSettings
};

struct MainMenuFrame final
{
	float Height = 0.0f;
	MainMenuAction Action = MainMenuAction::None;
};

class MainMenuBarPanel final
{
public:
	MainMenuFrame Draw(LevelSession* levels, Window& window, bool bCanCompileShaders);
	void DrawHelpWindow() noexcept;

private:
	bool m_bHelpOpen = false;
};
