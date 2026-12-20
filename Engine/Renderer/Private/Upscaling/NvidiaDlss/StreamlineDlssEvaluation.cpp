#include "../../PCH.h"
#include "Upscaling/NvidiaDlss/StreamlineDlssEvaluation.h"

#include "Streamline/StreamlineDlssOptions.h"
#include "Streamline/StreamlineFrameEvaluation.h"
#include "Streamline/StreamlineResourceInterop.h"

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

bool EvaluateStreamlineDlssFrame(
	const ImageProviderFrameInput& frameInput,
	EUpscalerQualityMode qualityMode,
	sl::ViewportHandle viewport,
	const StreamlineFrameResources& resources,
	RenderViewportExtent outputExtent)
{
	StreamlineFrameEvaluation frameEvaluation(viewport, resources.GetCommandList());
	if (!frameEvaluation.AcquireFrameToken(frameInput.FrameId))
	{
		SPDLOG_LOGGER_ERROR(g_streamlineDlssEvaluationLogger, "DLSS could not acquire the frame token for frame {}.", frameInput.FrameId);
		return false;
	}

	if (!ConfigureStreamlineDlss(viewport, qualityMode, outputExtent))
	{
		SPDLOG_LOGGER_ERROR(g_streamlineDlssEvaluationLogger, "DLSS rejected the output extent {}x{}.", outputExtent.Width, outputExtent.Height);
		return false;
	}
	if (!frameEvaluation.SetViewConstants(frameInput))
	{
		SPDLOG_LOGGER_ERROR(g_streamlineDlssEvaluationLogger, "DLSS rejected the view constants for frame {}.", frameInput.FrameId);
		return false;
	}

	const sl::Result tagResult = resources.TagForFrame(frameEvaluation.GetFrameToken(), viewport);
	if (tagResult != sl::Result::eOk)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineDlssEvaluationLogger, "DLSS resource tagging failed with SDK result {}.", static_cast<int>(tagResult));
		return false;
	}

	const bool bEvaluated = frameEvaluation.Evaluate(sl::kFeatureDLSS);
	if (!bEvaluated)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineDlssEvaluationLogger, "Streamline rejected DLSS evaluation for frame {}.", frameInput.FrameId);
	}
	return bEvaluated;
}
