#include "../../PCH.h"
#include "Upscaling/NvidiaDlss/StreamlineDlssEvaluation.h"

#include "Streamline/StreamlineDlssOptions.h"
#include "Streamline/StreamlineFrameEvaluation.h"
#include "Streamline/StreamlineResourceInterop.h"
#include "Upscaling/NvidiaDlss/StreamlineDlssResourceTags.h"

#include <sl_dlss.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineDlssEvaluationLogger, "Renderer.Streamline.DLSS");

RenderViewportExtent QueryStreamlineDlssOptimalRenderExtent(RenderViewportExtent outputExtent, EUpscalerQualityMode qualityMode) noexcept
{
	sl::DLSSOptimalSettings settings{};
	const sl::DLSSOptions options = BuildStreamlineDlssOptions(qualityMode, outputExtent);
	if (slDLSSGetOptimalSettings(options, settings) != sl::Result::eOk)
	{
		Diagnostics::Fatal(g_streamlineDlssEvaluationLogger, __FILE__, __LINE__, "Streamline DLSS could not resolve its render extent.");
	}
	return RenderViewportExtent{settings.optimalRenderWidth, settings.optimalRenderHeight};
}

static bool HasValidDlssInputs(const UpscalerEvaluationDesc& evaluation) noexcept
{
	return evaluation.NativeCommandList
	    && AreStreamlineTextureViewsValid(
	        evaluation.BackendApi,
	        evaluation.NativeScalingInputColorView,
	        evaluation.NativeDepthView,
	        evaluation.NativeMotionVectorsView,
	        evaluation.NativeExposureView,
	        evaluation.NativeScalingOutputColorView);
}

bool EvaluateStreamlineDlssFrame(const ImageProviderFrameInput& frameInput, EUpscalerQualityMode qualityMode, sl::ViewportHandle viewport, const UpscalerEvaluationDesc& evaluation)
{
	if (!HasValidDlssInputs(evaluation))
	{
		return false;
	}

	StreamlineFrameEvaluation frameEvaluation(viewport, evaluation.NativeCommandList);
	if (!frameEvaluation.AcquireFrameToken(frameInput.FrameId))
	{
		return false;
	}

	const bool bConfigured = ConfigureStreamlineDlss(viewport, qualityMode, evaluation.OutputExtent);
	if (!bConfigured || !frameEvaluation.SetViewConstants(frameInput))
	{
		return false;
	}

	if (TagDlssResourcesForFrame(frameEvaluation.GetFrameToken(), viewport, evaluation) != sl::Result::eOk)
	{
		return false;
	}

	return frameEvaluation.Evaluate(sl::kFeatureDLSS);
}
