// Ray Tracing Scene controls in the settings window.

#include "Settings/Rendering/RenderingSections.h"

#include "Settings/ConsoleVariableWidgets.h"

void DrawRayTracingSceneSettings(ConsoleVariableControlRequest& edits)
{
	DrawConsoleVariableCheckbox("Refit TLAS", "r.Scene.RayTracing.Tlas.Refit", edits);
}
