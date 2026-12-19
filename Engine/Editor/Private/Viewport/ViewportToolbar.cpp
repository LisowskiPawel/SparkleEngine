#include "Viewport/ViewportToolbar.h"

#include "Icons/EditorIcon.h"
#include "Viewport/ViewportCameraProperties.h"
#include "Viewport/ViewportShowMenu.h"
#include "Viewport/ViewportViewModeMenu.h"

#include <imgui.h>

#include <string>
#include <string_view>

ViewportToolbar::ViewportToolbar(EditorViewportSettings& viewportSettings, const EngineRenderingSettingsState& renderingDefaults, const CVarControlExecutor& consoleVariables) noexcept :
	m_viewportSettings(viewportSettings),
	m_renderingDefaults(renderingDefaults),
	m_consoleVariables(consoleVariables)
{
}

std::optional<RenderViewMode> ViewportToolbar::Draw(float width, std::string_view levelName, RenderViewMode viewMode, bool bDisableInteraction)
{
	const bool bCompactToolbar = width < 760.0f;

	const bool bShowLevel = width >= 480.0f;
	if (bShowLevel)
	{
		const std::string name(levelName.empty() ? "No level" : levelName);
		const std::string label = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Level, name.c_str());
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%s", label.c_str());
		ImGui::SameLine();
	}
	ViewportCameraProperties::Draw(m_viewportSettings, m_renderingDefaults, bDisableInteraction);
	ImGui::SameLine();
	const auto selection = DrawViewportViewModeMenu(viewMode, bDisableInteraction, bCompactToolbar);
	ImGui::SameLine();
	DrawViewportShowMenu(m_consoleVariables, bDisableInteraction, m_showControlError);
	if (!bCompactToolbar)
	{
		const ImGuiIO& io = ImGui::GetIO();
		ImGui::SameLine();
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%.1f FPS  %.2f ms", io.Framerate, io.DeltaTime * 1000.0f);
	}
	return selection;
}
