// Translates the renderer's upscaling settings into the options the DLSS features understand.

#include "PCH.h"
#include "Streamline/StreamlineDlssOptions.h"
#include "Streamline/StreamlineViewConstants.h"

#include <sl_dlss_d.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineDlssOptionsLogger, "Renderer.Streamline.DLSS");
SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineRayReconstructionLogger, "Renderer.Streamline.DLSS_RR");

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

bool ConfigureStreamlineDlss(sl::ViewportHandle viewport, UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept
{
	const sl::DLSSOptions options = BuildStreamlineDlssOptions(qualityMode, outputExtent);
	const sl::Result result = slDLSSSetOptions(viewport, options);
	if (result != sl::Result::eOk)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineDlssOptionsLogger, "DLSS rejected the output extent {}x{}. SDK result {}.", outputExtent.Width, outputExtent.Height, static_cast<int>(result));
	}
	return result == sl::Result::eOk;
}

bool ConfigureStreamlineRayReconstruction(sl::ViewportHandle viewport, UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent, const ViewCameraUniformData& camera) noexcept
{
	sl::DLSSDOptions options{};
	options.mode = ToStreamlineDlssMode(qualityMode);
	options.outputWidth = outputExtent.Width;
	options.outputHeight = outputExtent.Height;
	options.colorBuffersHDR = sl::Boolean::eTrue;
	options.normalRoughnessMode = sl::DLSSDNormalRoughnessMode::eUnpacked;
	options.alphaUpscalingEnabled = sl::Boolean::eFalse;
	options.dlaaPreset = sl::DLSSDPreset::ePresetD;
	options.qualityPreset = sl::DLSSDPreset::ePresetD;
	options.balancedPreset = sl::DLSSDPreset::ePresetD;
	options.performancePreset = sl::DLSSDPreset::ePresetD;
	options.ultraPerformancePreset = sl::DLSSDPreset::ePresetD;
	options.ultraQualityPreset = sl::DLSSDPreset::ePresetD;
	options.worldToCameraView = ToStreamlineMatrix(camera.ViewMTX);
	options.cameraViewToWorld = ToStreamlineMatrix(camera.InvViewMTX);
	const sl::Result result = slDLSSDSetOptions(viewport, options);
	if (result != sl::Result::eOk)
	{
		SPDLOG_LOGGER_ERROR(
			g_streamlineRayReconstructionLogger,
			"Ray Reconstruction rejected the output extent {}x{}. SDK result {}.",
			outputExtent.Width,
			outputExtent.Height,
			static_cast<int>(result));
	}
	return result == sl::Result::eOk;
}
