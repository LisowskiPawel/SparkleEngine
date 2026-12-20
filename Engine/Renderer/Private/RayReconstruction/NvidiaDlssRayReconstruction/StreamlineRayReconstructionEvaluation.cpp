#include "RayReconstruction/NvidiaDlssRayReconstruction/StreamlineRayReconstructionEvaluation.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Streamline/StreamlineDlssOptions.h"
#include "Streamline/StreamlineFrameEvaluation.h"
#include "Streamline/StreamlineResourceInterop.h"
#include "Streamline/StreamlineViewConstants.h"

#include <sl_dlss_d.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineRayReconstructionLogger, "Renderer.Streamline.DLSS_RR");

static bool ConfigureRayReconstruction(sl::ViewportHandle viewport, EUpscalerQualityMode qualityMode, RenderViewportExtent outputExtent, const ViewCameraUniformData& camera) noexcept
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

bool EvaluateStreamlineRayReconstructionFrame(
	const ImageProviderFrameInput& frameInput,
	EUpscalerQualityMode qualityMode,
	sl::ViewportHandle viewport,
	const StreamlineFrameResources& resources,
	RenderViewportExtent outputExtent)
{
	StreamlineFrameEvaluation frameEvaluation(viewport, resources);
	if (!frameEvaluation.AcquireFrameToken(frameInput.FrameId))
	{
		return false;
	}

	if (!ConfigureStreamlineDlss(viewport, qualityMode, outputExtent))
	{
		return false;
	}

	if (!ConfigureRayReconstruction(viewport, qualityMode, outputExtent, frameInput.Camera))
	{
		return false;
	}

	return frameEvaluation.Evaluate(sl::kFeatureDLSS_RR, frameInput);
}
