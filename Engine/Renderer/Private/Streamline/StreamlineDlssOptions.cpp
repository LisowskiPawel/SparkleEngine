#include "../PCH.h"
#include "Streamline/StreamlineDlssOptions.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineDlssOptionsLogger, "Renderer.Streamline.DLSS");

sl::DLSSMode ToStreamlineDlssMode(EUpscalerQualityMode mode) noexcept
{
	switch (mode)
	{
		case EUpscalerQualityMode::NativeAA:
			return sl::DLSSMode::eDLAA;
		case EUpscalerQualityMode::Quality:
			return sl::DLSSMode::eMaxQuality;
		case EUpscalerQualityMode::Balanced:
			return sl::DLSSMode::eBalanced;
		case EUpscalerQualityMode::Performance:
			return sl::DLSSMode::eMaxPerformance;
		case EUpscalerQualityMode::UltraPerformance:
			return sl::DLSSMode::eUltraPerformance;
	}

	return sl::DLSSMode::eMaxQuality;
}

sl::DLSSOptions BuildStreamlineDlssOptions(EUpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept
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

bool ConfigureStreamlineDlss(sl::ViewportHandle viewport, EUpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept
{
	const auto options = BuildStreamlineDlssOptions(qualityMode, outputExtent);
	const sl::Result result = slDLSSSetOptions(viewport, options);
	if (result != sl::Result::eOk)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineDlssOptionsLogger, "DLSS rejected the output extent {}x{}. SDK result {}.", outputExtent.Width, outputExtent.Height, static_cast<int>(result));
	}
	return result == sl::Result::eOk;
}
