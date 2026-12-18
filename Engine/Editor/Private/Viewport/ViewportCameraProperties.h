#pragma once

class EditorViewportSettings;
struct EngineRenderingSettingsState;

namespace ViewportCameraProperties
{
	void Draw(EditorViewportSettings& settings, const EngineRenderingSettingsState& renderingDefaults, bool bDisableInteraction, bool bCompact) noexcept;
}
