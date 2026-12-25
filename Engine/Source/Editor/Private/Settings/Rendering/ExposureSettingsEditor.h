// Exposure controls: the renderer-wide exposure settings and a viewport's overrides of them.

#pragma once

struct CVarControlRequest;
struct ViewportExposureOverrides;

namespace ExposureSettingsEditor
{
	void DrawSettings(CVarControlRequest& edits);
	// An override that is switched on starts from the renderer-wide value.
	void DrawOverrides(ViewportExposureOverrides& overrides);
}
