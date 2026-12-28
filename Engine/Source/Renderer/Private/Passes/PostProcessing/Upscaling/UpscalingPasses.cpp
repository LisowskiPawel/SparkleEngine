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
	const bool bIsSceneColorHdr = IsSceneColorHdr(viewMode);
	if (!bIsSceneColorHdr)
	{
		return outputExtent;
	}

	switch (GetUpscaler(viewMode))
	{
		case UpscalerKind::Linear:
		{
			auto renderExtent = ResolveLinearRenderExtent(outputExtent);
			return renderExtent;
		}

		case UpscalerKind::NvidiaDlss:
		{
			auto renderExtent = ResolveDlssRenderExtent(outputExtent);
			return renderExtent;
		}
	}

	throw Diagnostics::Error("The render extent was requested for an unknown upscaler.");
}

float GetUpscalerMipBias(RenderViewMode viewMode, float renderFraction)
{
	// DLSS rebuilds the output from textures read one level finer (DLSS Programming Guide, section 3.5).
	const auto upscalerMipBias = GetUpscaler(viewMode) == UpscalerKind::NvidiaDlss ? std::log2(renderFraction) - 1.0f : 0.0f;
	return upscalerMipBias;
}

bool UpscalerIntegratesJitter(RenderViewMode viewMode)
{
	const bool bUpscalerIntegratesJitter = GetUpscaler(viewMode) == UpscalerKind::NvidiaDlss;
	return bUpscalerIntegratesJitter;
}

FrameGraphTextureHandle AddUpscalingPasses(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, const GBufferTextures& gbuffer, FrameGraphTextureHandle exposure)
{
	const RenderViewportExtent outputExtent = frame.View.OutputExtent;
	const bool bAtOutputResolution = sceneColor.Extent == outputExtent;
	switch (GetUpscaler(frame.View.ViewMode))
	{
		case UpscalerKind::Linear:
		{
			const auto addUpscalingPasses = bAtOutputResolution ? sceneColor.Texture : AddLinearUpscalingPass(graph, sceneColor.Texture, outputExtent);
			return addUpscalingPasses;
		}

		case UpscalerKind::NvidiaDlss:
			// Ray Reconstruction may have already resolved both size and jitter.
			{
				const bool bCanBypass = bAtOutputResolution && !sceneColor.JitterNdc;
				if (bCanBypass)
				{
					return sceneColor.Texture;
				}
			}

			{
				auto resolvedAddUpscalingPasses = AddDlssUpscalingPass(graph, frame, sceneColor, gbuffer, exposure);
				return resolvedAddUpscalingPasses;
			}
	}

	throw Diagnostics::Error("The upscaling stage was asked for an unknown upscaler.");
}

void ReleaseUpscaler(UpscalerKind upscaler) noexcept
{
	const bool bIsNvidiaDlss = upscaler == UpscalerKind::NvidiaDlss;
	if (bIsNvidiaDlss)
	{
		ReleaseDlss();
	}
}
