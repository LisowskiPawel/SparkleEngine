#pragma once

class EditorViewportSettings;
struct EngineRenderingSettingsState;
struct RenderViewportExtent;

namespace ViewportCameraProperties
{
	void Draw(EditorViewportSettings& settings, const EngineRenderingSettingsState& renderingDefaults, RenderViewportExtent extent, bool bDisableInteraction);
}
