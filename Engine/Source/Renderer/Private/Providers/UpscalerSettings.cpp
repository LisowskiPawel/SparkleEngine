#include "Providers/UpscalerSettings.h"

ConsoleVariable<EUpscalerProviderKind> CVarUpscalerProvider("r.Upscaler.Provider", EUpscalerProviderKind::Linear, "Renderer upscaler provider: 0=Linear, 1=NVIDIA DLSS.");
ConsoleVariable<EUpscalerQualityMode> CVarUpscalerQualityMode(
	"r.Upscaler.QualityMode",
	EUpscalerQualityMode::NativeAA,
	"Renderer upscaler quality mode: 0=NativeAA, 1=Quality, 2=Balanced, 3=Performance, 4=UltraPerformance.");

std::uint32_t GetUpscalerProviderSelectionKey() noexcept
{
	return static_cast<std::uint32_t>(CVarUpscalerProvider.Get());
}
