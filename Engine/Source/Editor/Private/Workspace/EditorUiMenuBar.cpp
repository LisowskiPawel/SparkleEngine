// The editor's main menu bar: the level, shader and panel actions and the window controls at the top of the window.

#include "Workspace/EditorUiImplementation.h"
#include "Icons/EditorGlyphs.h"

#include "GameFramework/Public/Level/LevelSession.h"
#include "Platform/Public/Window/Window.h"

#include <imgui.h>

#include <algorithm>

static void DrawOpenLevelMenu(LevelSession& levels)
{
	const std::string_view active = levels.GetActiveLevelName();
	for (const std::string& name : levels.GetRegisteredLevelNames())
	{
		const bool bActive = name == active;
		const std::string levelLabel = EditorGlyphs::Label(EditorGlyphs::Level, name);
		const bool bMenuItem = ImGui::MenuItem(levelLabel.c_str(), nullptr, bActive, !bActive);
		if (bMenuItem)
		{
			levels.RequestLevelChange(name);
		}
	}
}

static void DrawLevelActions(LevelSession& levels)
{
	static const std::string openLabel = EditorGlyphs::Label(EditorGlyphs::FolderOpen, "Open Level");
	const bool bMenuOpen = ImGui::BeginMenu(openLabel.c_str());
	if (bMenuOpen)
	{
		DrawOpenLevelMenu(levels);
		ImGui::EndMenu();
	}

	const bool bCanReload = levels.HasActiveLevel() || levels.IsLevelChangeInProgress();
	static const std::string reloadLabel = EditorGlyphs::Label(EditorGlyphs::Reload, "Reload Level");
	const bool bMenuItem = ImGui::MenuItem(reloadLabel.c_str(), nullptr, false, bCanReload);
	if (bMenuItem)
	{
		levels.RequestLevelReload();
	}

	static const std::string saveLabel = EditorGlyphs::Label(EditorGlyphs::Save, "Save Scene Properties");
	const bool bSaveRequested = levels.CanSaveActiveLevel() && ImGui::MenuItem(saveLabel.c_str());
	if (bSaveRequested)
	{
		levels.SaveActiveLevel();
	}
}

void EditorUiImplementation::DrawShaderMenu()
{
	static const std::string shadersLabel = EditorGlyphs::Label(EditorGlyphs::Shader, "Shaders");
	const bool bMenuOpen = ImGui::BeginMenu(shadersLabel.c_str());
	if (!bMenuOpen)
	{
		return;
	}

	const bool bCanCompile = m_consolePanel.CanCompileShaders();
	static const std::string compileLabel = EditorGlyphs::Label(EditorGlyphs::Shader, "Recompile Shaders");
	const bool bCompile = ImGui::MenuItem(compileLabel.c_str(), nullptr, false, bCanCompile);
	static const std::string symbolsLabel = EditorGlyphs::Label(EditorGlyphs::Shader, "Recompile with Symbols");
	const bool bCompileSymbols = ImGui::MenuItem(symbolsLabel.c_str(), nullptr, false, bCanCompile);
	const bool bCompileRequested = bCompile || bCompileSymbols;
	if (bCompileRequested)
	{
		m_consolePanel.CompileShaders(bCompileSymbols);
	}

	static const std::string reloadLabel = EditorGlyphs::Label(EditorGlyphs::Reload, "Reload Cooked Shaders");
	m_bShaderReloadRequested |= ImGui::MenuItem(reloadLabel.c_str());
	ImGui::EndMenu();
}

// Lets the user drag, minimize, maximize and close the editor window from its menu bar.
static void DrawTitleBarWindowControls(Window& window) noexcept
{
	const bool bIsFullScreen = window.IsFullScreen();
	if (bIsFullScreen)
	{
		return;
	}

	const float buttonHeight = ImGui::GetFrameHeight();
	const float buttonWidth = buttonHeight * 1.35f;
	const float gap = ImGui::GetStyle().ItemSpacing.x;
	const float controlsWidth = 3.0f * (buttonWidth + gap);
	ImGui::SameLine();
	const float dragRegionWidth = (std::max) (1.0f, ImGui::GetContentRegionAvail().x - controlsWidth);

	const ImVec2 dragStart = ImGui::GetCursorScreenPos();
	window.SetTitleBarDragRegion(dragStart.x, dragStart.y, dragStart.x + dragRegionWidth, dragStart.y + buttonHeight);
	ImGui::Dummy(ImVec2(dragRegionWidth, buttonHeight));

	const ImVec2 buttonSize(buttonWidth, buttonHeight);
	ImGui::SameLine();
	const bool bMinimizePressed = ImGui::Button("\xe2\x88\x92##Minimize", buttonSize);
	if (bMinimizePressed)
	{
		window.Minimize();
	}

	ImGui::SetItemTooltip("Minimize");

	ImGui::SameLine();
	const bool bMaximized = window.IsMaximized();
	static const std::string restore = EditorGlyphs::Label(EditorGlyphs::WindowRestore, "###Maximize");
	static const std::string maximize = EditorGlyphs::Label(EditorGlyphs::WindowMaximize, "###Maximize");
	const std::string& maximizeLabel = bMaximized ? restore : maximize;
	const bool bButtonPressed = ImGui::Button(maximizeLabel.c_str(), buttonSize);
	if (bButtonPressed)
	{
		window.ToggleMaximizeRestore();
	}

	ImGui::SetItemTooltip("%s", bMaximized ? "Restore" : "Maximize");

	ImGui::SameLine();
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.68f, 0.19f, 0.22f, 1.0f));
	const bool bClose = ImGui::Button("\xc3\x97##Close", buttonSize);
	ImGui::PopStyleColor();
	if (bClose)
	{
		window.RequestClose();
	}

	ImGui::SetItemTooltip("Close");
}

float EditorUiImplementation::DrawMenuBar()
{
	const bool bBeginMainMenuBar = ImGui::BeginMainMenuBar();
	if (!bBeginMainMenuBar)
	{
		return 0.0f;
	}

	const float height = ImGui::GetWindowHeight();
	const bool bFileOpen = ImGui::BeginMenu("File");
	if (bFileOpen)
	{
		DrawLevelActions(m_levelSession);
		static const std::string captureLabel = EditorGlyphs::Label(EditorGlyphs::Save, "Capture Viewport");
		m_bViewportCaptureRequested |= ImGui::MenuItem(captureLabel.c_str());
		DrawShaderMenu();
		ImGui::Separator();
		const bool bQuitPressed = ImGui::MenuItem("Quit", "Alt+F4");
		if (bQuitPressed)
		{
			m_window.RequestClose();
		}

		ImGui::EndMenu();
	}

	const bool bWindowOpen = ImGui::BeginMenu("Window");
	if (bWindowOpen)
	{
		static const std::string consoleLabel = EditorGlyphs::Label(EditorGlyphs::Console, "Console");
		const bool bMenuItem = ImGui::MenuItem(consoleLabel.c_str(), "~");
		if (bMenuItem)
		{
			m_consolePanel.RequestFocus();
		}

		static const std::string settingsLabel = EditorGlyphs::Label(EditorGlyphs::Settings, "Settings");
		const bool bIsMenuItem = ImGui::MenuItem(settingsLabel.c_str());
		if (bIsMenuItem)
		{
			m_settingsPanel.Open();
		}

		ImGui::EndMenu();
	}

	const bool bHelpOpen = ImGui::BeginMenu("Help");
	if (bHelpOpen)
	{
		ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetFontSize() * 28.0f);
		ImGui::TextUnformatted("Hold right mouse over the viewport to look. W/A/S/D or arrows move, E/Space up, Q/C down. Shift accelerates, and the wheel changes speed.");
		ImGui::TextUnformatted("Esc releases the mouse. Ctrl+Z undoes an edit. Ctrl+Y redoes it.");
		ImGui::PopTextWrapPos();
		ImGui::EndMenu();
	}

	DrawTitleBarWindowControls(m_window);
	ImGui::EndMainMenuBar();
	return height;
}
