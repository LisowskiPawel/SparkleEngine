#include "Workspace/UIImplementation.h"

#include "Level/LevelSession.h"
#include "Workspace/TitleBarWindowControls.h"
#include "Icons/EditorIcon.h"
#include "Window/Window.h"

#include <imgui.h>

static void DrawOpenLevelMenu(LevelSession& levels)
{
	const std::string_view active = levels.GetActiveLevelName();
	for (const std::string& name : levels.GetRegisteredLevelNames())
	{
		const bool bActive = name == active;
		const std::string label = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Level, name.c_str());
		if (ImGui::MenuItem(label.c_str(), nullptr, bActive, !bActive))
		{
			levels.RequestLevelChange(name);
		}
	}
}

static void DrawLevelActions(LevelSession* levels)
{
	const std::string openLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::FolderOpen, "Open Level");
	if (ImGui::BeginMenu(openLabel.c_str(), levels != nullptr))
	{
		DrawOpenLevelMenu(*levels);
		ImGui::EndMenu();
	}
	const bool bHasActiveLevel = levels && levels->HasActiveLevel();
	const bool bLoadingLevel = levels && levels->IsLevelChangeInProgress();
	const bool bCanReload = bHasActiveLevel || bLoadingLevel;
	if (ImGui::MenuItem("Reload Level", nullptr, false, bCanReload))
	{
		levels->RequestLevelReload();
	}
	if (levels && levels->CanSaveActiveLevel())
	{
		const std::string saveLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Save, "Save Scene Properties");
		if (ImGui::MenuItem(saveLabel.c_str()))
		{
			levels->SaveActiveLevel();
		}
	}
}

void UI::Implementation::DrawShaderMenu()
{
	const std::string label = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Shader, "Shaders");
	if (!ImGui::BeginMenu(label.c_str()))
	{
		return;
	}

	const bool bCanCompile = m_console.CanCompileShaders();
	const bool bCompile = ImGui::MenuItem("Recompile Shaders", nullptr, false, bCanCompile);
	const bool bCompileSymbols = ImGui::MenuItem("Recompile with Symbols", nullptr, false, bCanCompile);
	if (bCompile || bCompileSymbols)
	{
		m_console.CompileShaders(bCompileSymbols);
		m_consolePanel.RequestFocus();
	}

	const std::string reload = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Reload, "Reload Cooked Shaders");
	m_bShaderReloadRequested |= ImGui::MenuItem(reload.c_str());
	ImGui::EndMenu();
}

float UI::Implementation::DrawMenuBar()
{
	if (!ImGui::BeginMainMenuBar())
	{
		return 0.0f;
	}

	const float height = ImGui::GetWindowHeight();
	if (ImGui::BeginMenu("File"))
	{
		DrawLevelActions(m_levelSession);
		const std::string capture = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Save, "Capture Viewport");
		m_bViewportCaptureRequested |= ImGui::MenuItem(capture.c_str());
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
		const std::string console = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Console, "Console");
		const std::string settings = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Settings, "Settings");
		if (ImGui::MenuItem(console.c_str(), "~"))
		{
			m_consolePanel.RequestFocus();
		}
		if (ImGui::MenuItem(settings.c_str()))
		{
			m_settingsPanel.Open();
		}
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Help"))
	{
		const std::string controls = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Help, "Controls");
		m_bHelpOpen |= ImGui::MenuItem(controls.c_str());
		ImGui::EndMenu();
	}
	DrawTitleBarWindowControls(m_window);
	ImGui::EndMainMenuBar();
	return height;
}

void UI::Implementation::DrawHelpWindow() noexcept
{
	if (!m_bHelpOpen)
	{
		return;
	}
	ImGui::SetNextWindowSize(ImVec2(520.0f, 320.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Editor Help", &m_bHelpOpen))
	{
		ImGui::TextWrapped("Hold right mouse over the viewport to look. W/A/S/D or arrows move, E/Space up, Q/C down, Shift accelerates, and the wheel changes speed. Esc releases the mouse.");
		ImGui::TextWrapped("Ctrl+Z undoes an edit. Ctrl+Y redoes it.");
	}
	ImGui::End();
}
