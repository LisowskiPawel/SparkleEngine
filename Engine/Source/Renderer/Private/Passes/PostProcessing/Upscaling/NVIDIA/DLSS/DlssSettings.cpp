// DLSS options for Super Resolution and Ray Reconstruction.

#include "PCH.h"
#include "Passes/PostProcessing/Upscaling/NVIDIA/DLSS/DlssSettings.h"

#include "Integrations/NVIDIA/Streamline/StreamlineFeaturePass.h"

static sl::DLSSMode ToStreamlineDlssMode(UpscalerQualityMode mode) noexcept
{
	switch (mode)
	{
		case UpscalerQualityMode::Native:
			return sl::DLSSMode::eDLAA;
		case UpscalerQualityMode::Quality:
			return sl::DLSSMode::eMaxQuality;
		case UpscalerQualityMode::Balanced:
			return sl::DLSSMode::eBalanced;
		case UpscalerQualityMode::Performance:
			return sl::DLSSMode::eMaxPerformance;
		case UpscalerQualityMode::UltraPerformance:
			return sl::DLSSMode::eUltraPerformance;
	}

	return sl::DLSSMode::eMaxQuality;
}

sl::DLSSOptions GetDlssOptions(RenderViewportExtent outputExtent, UpscalerQualityMode qualityMode) noexcept
{
	sl::DLSSOptions options{};
	options.mode = ToStreamlineDlssMode(qualityMode);
	options.outputWidth = outputExtent.Width;
	options.outputHeight = outputExtent.Height;
	options.colorBuffersHDR = sl::Boolean::eTrue;
	options.useAutoExposure = sl::Boolean::eFalse;
	options.alphaUpscalingEnabled = sl::Boolean::eFalse;
	return options;
}

void SetStreamlineDlssOptions(const sl::DLSSOptions& options)
{
	const sl::Result result = slDLSSSetOptions(kStreamlineViewport, options);
	RequireStreamlineSuccess(result, "the DLSS options");
}
