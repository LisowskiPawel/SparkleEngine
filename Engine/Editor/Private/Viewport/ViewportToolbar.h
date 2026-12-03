#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Renderer/Public/Viewport/RenderViewMode.h"

#include <optional>
#include <string>
#include <string_view>

class EditorViewportSession;
struct EngineRenderingSettingsState;

struct ViewportToolbarFrame final
{
	float Height = 0.0f;
	std::optional<RenderViewMode> SelectedViewMode;
};

// Owns viewport controls and toolbar layout.
// UI owns the borrowed session, rendering defaults and console executor; all
// three outlive this widget. Level names are borrowed only during Draw.
class ViewportToolbar final
{
public:
	ViewportToolbar(EditorViewportSession& viewportSession, const EngineRenderingSettingsState& renderingDefaults, const CVarControlExecutor& consoleVariables) noexcept;

	ViewportToolbar(const ViewportToolbar&) = delete;
	ViewportToolbar(ViewportToolbar&&) = delete;
	ViewportToolbar& operator=(const ViewportToolbar&) = delete;
	ViewportToolbar& operator=(ViewportToolbar&&) = delete;

	ViewportToolbarFrame Draw(float left, float top, float width, std::string_view levelName, RenderViewMode viewMode, bool bDisableInteraction) noexcept;

private:
	std::optional<RenderViewMode> DrawToolbarContents(float width, std::string_view levelName, RenderViewMode viewMode, bool bDisableInteraction) noexcept;
	void DrawCameraControls(bool bDisableInteraction, bool bCompact) noexcept;

	EditorViewportSession& m_viewportSession;
	const EngineRenderingSettingsState& m_renderingDefaults;
	const CVarControlExecutor& m_consoleVariables;
	std::string m_showControlError;
};
