// The quality mode shared by NVIDIA's DLSS features, in the form Streamline understands.

#include "PCH.h"
#include "Integrations/NVIDIA/Streamline/StreamlineDlssOptions.h"

#include "Integrations/NVIDIA/Streamline/StreamlineFeaturePass.h"

static sl::DLSSMode ToStreamlineDlssMode(UpscalerQualityMode mode) noexcept
{
	switch (mode)
	{
		case UpscalerQualityMode::NativeAA:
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

sl::DLSSOptions BuildStreamlineDlssOptions(UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept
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
