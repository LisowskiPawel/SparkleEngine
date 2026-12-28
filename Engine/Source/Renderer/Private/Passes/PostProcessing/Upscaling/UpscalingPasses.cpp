// The upscaling stage: picks an upscaler the device supports and brings the lit scene to the output resolution with it.

#include "Passes/PostProcessing/Upscaling/UpscalingPasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Passes/Lighting/LitSceneColor.h"
#include "Passes/PostProcessing/Upscaling/Linear/LinearUpscaling.h"
#include "Passes/PostProcessing/Upscaling/NVIDIA/DLSS/DlssUpscaling.h"
#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"
#include "Passes/RenderFrame.h"

const char* GetUpscalerName(UpscalerKind upscaler) noexcept
{
	switch (upscaler)
	{
		case UpscalerKind::Linear:
			return "Linear";
		case UpscalerKind::NvidiaDlss:
			return "NVIDIA DLSS";
	}
	return "Unknown";
}

static bool IsUpscalerSupported(UpscalerKind upscaler) noexcept
{
	switch (upscaler)
	{
		case UpscalerKind::Linear:
			return true;
		case UpscalerKind::NvidiaDlss:
			return IsDlssSupported();
	}
	return false;
}

UpscalerKind SelectUpscaler() noexcept
{
	const UpscalerKind requested = CVarUpscaler.Get();
	return IsUpscalerSupported(requested) ? requested : UpscalerKind::Linear;
}

RenderViewportExtent ResolveRenderExtent(UpscalerKind upscaler, UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent)
{
	switch (upscaler)
	{
		case UpscalerKind::Linear:
			return outputExtent;
		case UpscalerKind::NvidiaDlss:
			return ResolveDlssRenderExtent(qualityMode, outputExtent);
	}
	throw Diagnostics::Error("The render extent was requested for an unknown upscaler.");
}

bool UpscalerIntegratesJitter(UpscalerKind upscaler) noexcept
{
	return upscaler != UpscalerKind::Linear;
}

FrameGraphTextureHandle AddUpscalingPasses(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, const GBufferTextures& gbuffer, FrameGraphTextureHandle exposure)
{
	if (sceneColor.IsResolved(frame.View.outputExtent))
	{
		return sceneColor.Texture;
	}

	switch (frame.View.upscaler)
	{
		case UpscalerKind::Linear:
			return AddLinearUpscalingPass(graph, sceneColor, frame.View.outputExtent);
		case UpscalerKind::NvidiaDlss:
			return AddDlssUpscalingPass(graph, frame, sceneColor, gbuffer, exposure);
	}
	throw Diagnostics::Error("The upscaling stage was asked for an unknown upscaler.");
}

void ReleaseUpscaler(UpscalerKind upscaler) noexcept
{
	switch (upscaler)
	{
		case UpscalerKind::Linear:
			return;
		case UpscalerKind::NvidiaDlss:
			ReleaseDlss();
			return;
	}
}
