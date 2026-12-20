#include "RayReconstruction/NvidiaDlssRayReconstruction/StreamlineRayReconstructionEvaluation.h"

#include "Streamline/StreamlineDlssOptions.h"
#include "Streamline/StreamlineFrameEvaluation.h"
#include "Streamline/StreamlineResourceInterop.h"
#include "Streamline/StreamlineViewConstants.h"

#include <sl_dlss_d.h>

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
	return slDLSSDSetOptions(viewport, options) == sl::Result::eOk;
}

bool EvaluateStreamlineRayReconstructionFrame(
	const ImageProviderFrameInput& frameInput,
	EUpscalerQualityMode qualityMode,
	sl::ViewportHandle viewport,
	const StreamlineFrameResources& resources,
	RenderViewportExtent outputExtent)
{
	StreamlineFrameEvaluation frameEvaluation(viewport, resources.GetCommandList());
	if (!frameEvaluation.AcquireFrameToken(frameInput.FrameId))
	{
		return false;
	}

	if (!ConfigureStreamlineDlss(viewport, qualityMode, outputExtent))
	{
		return false;
	}

	const bool bConfigured = ConfigureRayReconstruction(viewport, qualityMode, outputExtent, frameInput.Camera);
	if (!bConfigured || !frameEvaluation.SetViewConstants(frameInput))
	{
		return false;
	}

	if (resources.TagForFrame(frameEvaluation.GetFrameToken(), viewport) != sl::Result::eOk)
	{
		return false;
	}

	return frameEvaluation.Evaluate(sl::kFeatureDLSS_RR);
}
