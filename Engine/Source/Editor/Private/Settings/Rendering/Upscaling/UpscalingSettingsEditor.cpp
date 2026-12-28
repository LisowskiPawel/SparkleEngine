// Upscaling controls in the settings window.

#include "Settings/Rendering/RenderingSections.h"

#include "Renderer/Public/Passes/PostProcessing/Upscaling/UpscalerKind.h"
#include "Renderer/Public/Passes/PostProcessing/Upscaling/UpscalerQualityMode.h"
#include "Settings/ConsoleVariableWidgets.h"

void DrawUpscalingSettings(ConsoleVariableControlRequest& edits)
{
	static constexpr ComboOption UpscalerOptions[] = {
		{"Linear", static_cast<int>(UpscalerKind::Linear)},
		{"NVIDIA DLSS", static_cast<int>(UpscalerKind::NvidiaDlss)},
	};

	static constexpr ComboOption QualityOptions[] = {
		{"Native", static_cast<int>(UpscalerQualityMode::Native)},
		{"Quality", static_cast<int>(UpscalerQualityMode::Quality)},
		{"Balanced", static_cast<int>(UpscalerQualityMode::Balanced)},
		{"Performance", static_cast<int>(UpscalerQualityMode::Performance)},
		{"Ultra performance", static_cast<int>(UpscalerQualityMode::UltraPerformance)},
	};
	DrawConsoleVariableCombo("Upscaler", "r.Upscaling.Provider", UpscalerOptions, edits);
	DrawConsoleVariableCombo("Quality mode", "r.Upscaling.QualityMode", QualityOptions, edits);
}
