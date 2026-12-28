// Display controls in the settings window.

#include "Settings/Rendering/RenderingSections.h"

#include "Settings/ConsoleVariableWidgets.h"

void DrawDisplaySettings(ConsoleVariableControlRequest& edits)
{
	DrawConsoleVariableCheckbox("VSync", "r.Rhi.Presentation.VSync", edits);
	DrawConsoleVariableCheckbox("Prefer high-performance adapter", "r.Rhi.Device.PreferHighPerformanceAdapter", edits);
}
