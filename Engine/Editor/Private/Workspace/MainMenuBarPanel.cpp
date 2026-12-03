#include "PCH.h"
#include "Workspace/MainMenuBarPanel.h"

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
	if (ImGui::MenuItem("Reload Level", nullptr, false, levels && (levels->HasActiveLevel() || levels->IsLevelChangeInProgress())))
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

static MainMenuAction DrawShaderMenu(bool bCanCompile)
{
	const std::string label = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Shader, "Shaders");
	if (!ImGui::BeginMenu(label.c_str()))
	{
		return MainMenuAction::None;
	}
	MainMenuAction action = MainMenuAction::None;
	if (ImGui::MenuItem("Recompile Shaders", nullptr, false, bCanCompile))
	{
		action = MainMenuAction::CompileShaders;
	}
	if (ImGui::MenuItem("Recompile with Symbols", nullptr, false, bCanCompile))
	{
		action = MainMenuAction::CompileShaderSymbols;
	}
	const std::string reloadLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Reload, "Reload Cooked Shaders");
	if (ImGui::MenuItem(reloadLabel.c_str()))
	{
		action = MainMenuAction::ReloadShaders;
	}
	ImGui::EndMenu();
	return action;
}

static MainMenuAction DrawFileMenu(LevelSession* levels, Window& window, bool bCanCompile)
{
	DrawLevelActions(levels);
	const std::string captureLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Save, "Capture Viewport");
	const bool bCapture = ImGui::MenuItem(captureLabel.c_str());
	const MainMenuAction shaderAction = DrawShaderMenu(bCanCompile);
	ImGui::Separator();
	if (ImGui::MenuItem("Quit", "Alt+F4"))
	{
		window.RequestClose();
	}
	return bCapture ? MainMenuAction::CaptureViewport : shaderAction;
}

static MainMenuAction DrawWindowMenu()
{
	const std::string consoleLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Console, "Console");
	const bool bOpenConsole = ImGui::MenuItem(consoleLabel.c_str(), "~");
	const std::string settingsLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Settings, "Settings");
	const bool bOpenSettings = ImGui::MenuItem(settingsLabel.c_str());
	return bOpenConsole ? MainMenuAction::OpenConsole : bOpenSettings ? MainMenuAction::OpenSettings : MainMenuAction::None;
}

MainMenuFrame MainMenuBarPanel::Draw(LevelSession* levels, Window& window, bool bCanCompileShaders)
{
	if (!ImGui::BeginMainMenuBar())
	{
		return {};
	}
	MainMenuFrame frame{.Height = ImGui::GetWindowSize().y};
	if (ImGui::BeginMenu("File"))
	{
		frame.Action = DrawFileMenu(levels, window, bCanCompileShaders);
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Window"))
	{
		frame.Action = DrawWindowMenu();
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Help"))
	{
		const std::string controlsLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Help, "Controls");
		if (ImGui::MenuItem(controlsLabel.c_str()))
		{
			m_bHelpOpen = true;
		}
		ImGui::EndMenu();
	}
	DrawTitleBarWindowControls(window);
	ImGui::EndMainMenuBar();
	return frame;
}

void MainMenuBarPanel::DrawHelpWindow() noexcept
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
