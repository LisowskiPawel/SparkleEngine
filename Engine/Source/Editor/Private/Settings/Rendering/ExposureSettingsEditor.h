#pragma once

struct EngineRenderingSettingsState;
struct EngineExposureSettings;
struct ViewportExposureOverrides;

namespace ExposureSettingsEditor
{
	bool DrawSettings(EngineRenderingSettingsState& draft);
	void DrawOverrides(ViewportExposureOverrides& overrides, const EngineExposureSettings& defaults);
}
