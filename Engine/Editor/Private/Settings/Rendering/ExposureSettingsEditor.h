#pragma once

struct EngineRenderingSettingsState;
struct ViewportExposureOverrides;

namespace ExposureSettingsEditor
{
	bool DrawSettings(EngineRenderingSettingsState& draft);
	void DrawOverrides(ViewportExposureOverrides& overrides, const EngineRenderingSettingsState& defaults);
}
