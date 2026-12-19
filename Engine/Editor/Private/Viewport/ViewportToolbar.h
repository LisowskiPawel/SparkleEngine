#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Renderer/Public/Viewport/RenderViewMode.h"

#include <optional>
#include <string>
#include <string_view>

class EditorViewportSettings;
struct EngineRenderingSettingsState;

// Draws viewport controls using workspace-owned settings and the ordered CVar executor.
class ViewportToolbar final
{
public:
	ViewportToolbar(EditorViewportSettings& viewportSettings, const EngineRenderingSettingsState& renderingDefaults, const CVarControlExecutor& consoleVariables) noexcept;

	ViewportToolbar(const ViewportToolbar&) = delete;
	ViewportToolbar(ViewportToolbar&&) = delete;
	ViewportToolbar& operator=(const ViewportToolbar&) = delete;
	ViewportToolbar& operator=(ViewportToolbar&&) = delete;

	std::optional<RenderViewMode> Draw(float width, std::string_view levelName, RenderViewMode viewMode, bool bDisableInteraction);

private:
	EditorViewportSettings& m_viewportSettings;
	const EngineRenderingSettingsState& m_renderingDefaults;
	const CVarControlExecutor& m_consoleVariables;
	std::string m_showControlError;
};
