// The upscaling stage: picks an upscaler the device supports and brings the lit scene to the output resolution with it.

#include "Passes/PostProcessing/Upscaling/UpscalingPasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Passes/Lighting/LitSceneColor.h"
#include "Passes/PostProcessing/Upscaling/Linear/LinearUpscaling.h"
#include "Passes/PostProcessing/Upscaling/NVIDIA/DLSS/DlssUpscaling.h"
#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/RenderFrame.h"

#include <cmath>

RenderViewportExtent ResolveRenderExtent(RenderViewMode viewMode, RenderViewportExtent outputExtent)
{
	// A display-referred debug view shows the original pixels.
	if (!IsSceneColorHdr(viewMode))
	{
		return outputExtent;
	}
	switch (GetUpscaler(viewMode))
	{
		case UpscalerKind::Linear:
			return ResolveLinearRenderExtent(outputExtent);
		case UpscalerKind::NvidiaDlss:
			return ResolveDlssRenderExtent(outputExtent);
	}
	throw Diagnostics::Error("The render extent was requested for an unknown upscaler.");
}

float GetUpscalerMipBias(RenderViewMode viewMode, float renderFraction)
{
	// DLSS rebuilds the output from textures read one level finer (DLSS Programming Guide, section 3.5).
	return GetUpscaler(viewMode) == UpscalerKind::NvidiaDlss ? std::log2(renderFraction) - 1.0f : 0.0f;
}

bool UpscalerIntegratesJitter(RenderViewMode viewMode)
{
	return GetUpscaler(viewMode) == UpscalerKind::NvidiaDlss;
}

FrameGraphTextureHandle AddUpscalingPasses(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, const GBufferTextures& gbuffer, FrameGraphTextureHandle exposure)
{
	const RenderViewportExtent outputExtent = frame.View.OutputExtent;
	const bool bAtOutputResolution = sceneColor.Extent == outputExtent;
	switch (GetUpscaler(frame.View.ViewMode))
	{
		case UpscalerKind::Linear:
			return bAtOutputResolution ? sceneColor.Texture : AddLinearUpscalingPass(graph, sceneColor.Texture, outputExtent);
		case UpscalerKind::NvidiaDlss:
			// Ray Reconstruction may have already resolved both size and jitter.
			if (bAtOutputResolution && !sceneColor.JitterNdc)
			{
				return sceneColor.Texture;
			}
			return AddDlssUpscalingPass(graph, frame, sceneColor, gbuffer, exposure);
	}
	throw Diagnostics::Error("The upscaling stage was asked for an unknown upscaler.");
}

void ReleaseUpscaler(UpscalerKind upscaler) noexcept
{
	if (upscaler == UpscalerKind::NvidiaDlss)
	{
		ReleaseDlss();
	}
}
