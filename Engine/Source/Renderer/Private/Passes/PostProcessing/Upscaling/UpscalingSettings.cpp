// The requested quality and the upscaler available for a view.

#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"

#include "Core/Public/Console/ConsoleVariable.h"
#include "Passes/PostProcessing/Upscaling/NVIDIA/DLSS/DlssUpscaling.h"
#include "Passes/Presentation/PresentationPolicy.h"

static ConsoleVariable<UpscalerKind> CVarUpscaler(
	"r.Upscaling.Provider",
	UpscalerKind::NvidiaDlss,
	"Upscaler of the scene color: 0=Linear, 1=NVIDIA DLSS. An upscaler the device does not support is replaced by Linear.",
	ConsoleVariableScope::UserSetting);

static ConsoleVariable<UpscalerQualityMode> CVarUpscalerQualityMode(
	"r.Upscaling.QualityMode",
	UpscalerQualityMode::Quality,
	"Upscaling input resolution: 0=Native, 1=Quality, 2=Balanced, 3=Performance, 4=UltraPerformance.",
	ConsoleVariableScope::UserSetting);

UpscalerQualityMode GetUpscalerQualityMode() noexcept
{
	auto upscalerQualityMode = CVarUpscalerQualityMode.Get();
	return upscalerQualityMode;
}

UpscalerKind GetUpscaler(RenderViewMode viewMode)
{
	// Display-referred debug views have no HDR scene colour for a temporal upscaler.
	const bool bRequestsDlss = CVarUpscaler.Get() == UpscalerKind::NvidiaDlss && IsSceneColorHdr(viewMode);
	const bool bUseDlss = bRequestsDlss && IsDlssSupported();
	if (bUseDlss)
	{
		return UpscalerKind::NvidiaDlss;
	}

	return UpscalerKind::Linear;
}

const char* GetUpscalerName()
{
	const auto upscalerName = GetUpscaler() == UpscalerKind::NvidiaDlss ? "NVIDIA DLSS" : "Linear";
	return upscalerName;
}
