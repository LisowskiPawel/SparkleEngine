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
		if (ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Level, name).c_str(), nullptr, bActive, !bActive))
		{
			levels.RequestLevelChange(name);
		}
	}
}

static void DrawLevelActions(LevelSession& levels)
{
	if (ImGui::BeginMenu(EditorGlyphs::Label(EditorGlyphs::FolderOpen, "Open Level").c_str()))
	{
		DrawOpenLevelMenu(levels);
		ImGui::EndMenu();
	}

	const bool bCanReload = levels.HasActiveLevel() || levels.IsLevelChangeInProgress();
	if (ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Reload, "Reload Level").c_str(), nullptr, false, bCanReload))
	{
		levels.RequestLevelReload();
	}
	if (levels.CanSaveActiveLevel() && ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Save, "Save Scene Properties").c_str()))
	{
		levels.SaveActiveLevel();
	}
}

void EditorUiImplementation::DrawShaderMenu()
{
	if (!ImGui::BeginMenu(EditorGlyphs::Label(EditorGlyphs::Shader, "Shaders").c_str()))
	{
		return;
	}

	const bool bCanCompile = m_consolePanel.CanCompileShaders();
	const bool bCompile = ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Shader, "Recompile Shaders").c_str(), nullptr, false, bCanCompile);
	const bool bCompileSymbols = ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Shader, "Recompile with Symbols").c_str(), nullptr, false, bCanCompile);
	if (bCompile || bCompileSymbols)
	{
		m_consolePanel.CompileShaders(bCompileSymbols);
	}
	m_bShaderReloadRequested |= ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Reload, "Reload Cooked Shaders").c_str());
	ImGui::EndMenu();
}

// Lets the user drag, minimize, maximize and close the editor window from its menu bar.
static void DrawTitleBarWindowControls(Window& window) noexcept
{
	if (window.IsFullScreen())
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
	if (ImGui::Button("\xe2\x88\x92##Minimize", buttonSize))
	{
		window.Minimize();
	}
	ImGui::SetItemTooltip("Minimize");

	ImGui::SameLine();
	const bool bMaximized = window.IsMaximized();
	static const std::string restore = EditorGlyphs::Label(EditorGlyphs::WindowRestore, "###Maximize");
	static const std::string maximize = EditorGlyphs::Label(EditorGlyphs::WindowMaximize, "###Maximize");
	const std::string& maximizeLabel = bMaximized ? restore : maximize;
	if (ImGui::Button(maximizeLabel.c_str(), buttonSize))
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
	if (!ImGui::BeginMainMenuBar())
	{
		return 0.0f;
	}

	const float height = ImGui::GetWindowHeight();
	if (ImGui::BeginMenu("File"))
	{
		DrawLevelActions(m_levelSession);
		m_bViewportCaptureRequested |= ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Save, "Capture Viewport").c_str());
		DrawShaderMenu();
		ImGui::Separator();
		if (ImGui::MenuItem("Quit", "Alt+F4"))
		{
			m_window.RequestClose();
		}
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Window"))
	{
		if (ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Console, "Console").c_str(), "~"))
		{
			m_consolePanel.RequestFocus();
		}
		if (ImGui::MenuItem(EditorGlyphs::Label(EditorGlyphs::Settings, "Settings").c_str()))
		{
			m_settingsPanel.Open();
		}
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Help"))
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
