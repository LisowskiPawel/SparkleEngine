// Lighting Denoising controls in the settings window.

#include "Settings/Rendering/RenderingSections.h"

#include "Renderer/Public/Passes/Lighting/Denoising/LightingDenoiserKind.h"
#include "Settings/ConsoleVariableWidgets.h"

void DrawLightingDenoisingSettings(ConsoleVariableControlRequest& edits)
{
	static constexpr ComboOption LightingDenoiserOptions[] = {
		{"Linear", static_cast<int>(LightingDenoiserKind::Linear)},
		{"NVIDIA DLSS Ray Reconstruction", static_cast<int>(LightingDenoiserKind::NvidiaDlssRayReconstruction)},
	};
	DrawConsoleVariableCombo("Denoiser", "r.Lighting.Denoising.Provider", LightingDenoiserOptions, edits);
}
