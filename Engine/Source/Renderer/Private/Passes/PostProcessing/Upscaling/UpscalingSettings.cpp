// The upscaler settings: which upscaler is asked for and at what quality.

#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"

ConsoleVariable<UpscalerKind> CVarUpscaler(
	"r.Upscaler.Provider",
	UpscalerKind::NvidiaDlss,
	"Upscaler of the scene color: 0=Linear, 1=NVIDIA DLSS. An upscaler the device does not support is replaced by Linear.",
	ConsoleVariableScope::UserSetting);
ConsoleVariable<UpscalerQualityMode> CVarUpscalerQualityMode(
	"r.Upscaler.QualityMode",
	UpscalerQualityMode::Quality,
	"Render resolution of an upscaler that offers a choice: 0=NativeAA, 1=Quality, 2=Balanced, 3=Performance, 4=UltraPerformance.",
	ConsoleVariableScope::UserSetting);
