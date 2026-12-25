// The editor's main menu: the level, shader and panel actions a user reaches from the top of the window.

#include "Workspace/EditorUiImplementation.h"
#include "Icons/EditorGlyphs.h"

#include "GameFramework/Public/Level/LevelSession.h"
#include "Workspace/TitleBarWindowControls.h"
#include "Platform/Public/Window/Window.h"

#include <imgui.h>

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
