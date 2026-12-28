// Geometry controls in the settings window.

#include "Settings/Rendering/RenderingSections.h"

#include "Renderer/Public/Passes/GBuffer/GBufferAlgorithm.h"
#include "Settings/ConsoleVariableWidgets.h"

void DrawGeometrySettings(ConsoleVariableControlRequest& edits)
{
	static constexpr ComboOption GBufferAlgorithmOptions[] = {
		{"Rasterized", static_cast<int>(GBufferAlgorithm::Rasterized)},
		{"Ray tracing", static_cast<int>(GBufferAlgorithm::RayTracing)},
	};
	DrawConsoleVariableCombo("GBuffer algorithm", "r.GBuffer.Algorithm", GBufferAlgorithmOptions, edits);
	DrawConsoleVariableCheckbox("Mesh auto batching", "r.Scene.Meshes.AutoBatching", edits);
}
