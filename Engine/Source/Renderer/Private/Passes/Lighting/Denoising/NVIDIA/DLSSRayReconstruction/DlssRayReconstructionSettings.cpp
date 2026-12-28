// The output resolution, quality and model for DLSS Ray Reconstruction.

#include "PCH.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstructionSettings.h"

#include "Integrations/NVIDIA/Streamline/StreamlineFeaturePass.h"
#include "Integrations/NVIDIA/Streamline/StreamlineViewConstants.h"
#include "Passes/PostProcessing/Upscaling/NVIDIA/DLSS/DlssSettings.h"
#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"
#include "View/RenderView.h"

#include <sl_dlss_d.h>

static void SetRayReconstructionOptions(const RenderView& view, const sl::DLSSOptions& dlssOptions)
{
	sl::DLSSDOptions options{};
	options.mode = dlssOptions.mode;
	options.outputWidth = dlssOptions.outputWidth;
	options.outputHeight = dlssOptions.outputHeight;
	options.colorBuffersHDR = sl::Boolean::eTrue;
	options.normalRoughnessMode = sl::DLSSDNormalRoughnessMode::ePacked;
	options.worldToCameraView = ToStreamlineMatrix(view.CameraUniform.WorldToViewMatrix);
	options.cameraViewToWorld = ToStreamlineMatrix(view.CameraUniform.ViewToWorldMatrix);

	// The latest transformer model of this SDK (sl_dlss_d.h). The default is the one before it.
	constexpr sl::DLSSDPreset latestModel = sl::DLSSDPreset::ePresetE;
	options.dlaaPreset = latestModel;
	options.qualityPreset = latestModel;
	options.balancedPreset = latestModel;
	options.performancePreset = latestModel;
	options.ultraPerformancePreset = latestModel;
	const sl::Result result = slDLSSDSetOptions(kStreamlineViewport, options);
	RequireStreamlineSuccess(result, "the DLSS Ray Reconstruction options");
}

// Ray Reconstruction takes the place of DLSS Super Resolution in a frame, so it delivers the output resolution when DLSS is
// the upscaler. Another upscaler still has its own work to do and gets the image at the resolution it was rendered in.
RenderViewportExtent ConfigureDlssRayReconstruction(const RenderView& view)
{
	const bool bUpscales = GetUpscaler(view.ViewMode) == UpscalerKind::NvidiaDlss;
	const sl::DLSSOptions options = bUpscales ? GetDlssOptions(view.OutputExtent) : GetDlssOptions(view.RenderExtent, UpscalerQualityMode::Native);
	SetStreamlineDlssOptions(options);
	SetRayReconstructionOptions(view, options);
	RenderViewportExtent configureDlssRayReconstruction = {options.outputWidth, options.outputHeight};
	return configureDlssRayReconstruction;
}
