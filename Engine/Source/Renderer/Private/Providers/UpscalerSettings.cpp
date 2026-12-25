// The upscaler settings: which provider resolves the image and at what quality.

#include "Providers/UpscalerSettings.h"

ConsoleVariable<UpscalerProviderKind> CVarUpscalerProvider("r.Upscaler.Provider", UpscalerProviderKind::Linear, "Renderer upscaler provider: 0=Linear, 1=NVIDIA DLSS.", ConsoleVariableScope::UserSetting);
ConsoleVariable<UpscalerQualityMode> CVarUpscalerQualityMode(
	"r.Upscaler.QualityMode",
	UpscalerQualityMode::NativeAA,
	"Renderer upscaler quality mode: 0=NativeAA, 1=Quality, 2=Balanced, 3=Performance, 4=UltraPerformance.",
	ConsoleVariableScope::UserSetting);
