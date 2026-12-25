#include "Passes/Presentation/Upscaling/SceneUpscalingPasses.h"

#include "FrameGraph/FrameGraph.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Passes/RenderFrameGraphFormats.h"
#include "Passes/RenderFrameGraphResources.h"
#include "Passes/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/Presentation/Upscaling/LinearUpscale.h"
#include "Streamline/NvidiaDlssUpscale.h"
#include "Providers/UpscalerPass.h"
#include "Providers/UpscalerSettings.h"

FrameGraphTextureHandle AddSceneUpscalingPass(
	FrameGraph& graph,
	const RenderFrameGraphSettings& settings,
	SceneUpscalingMethod method,
	FrameGraphTextureHandle inputColor,
	RendererImageProviderStack& imageProviders,
	const RenderFrameGraphResources& resources)
{
	const RenderViewportExtent outputExtent = settings.OutputExtent;
	const FrameGraphTextureDesc resolvedColorDesc = FrameGraphTextureDesc::CreateColor("ResolvedSceneColor", outputExtent.Width, outputExtent.Height, RenderFrameGraphFormats::SceneColor);
	const FrameGraphTextureHandle resolvedColor = graph.CreateTexture(resolvedColorDesc);

	const EUpscalerProviderKind provider = method == SceneUpscalingMethod::Linear ? EUpscalerProviderKind::Linear : CVarUpscalerProvider.Get();
	switch (provider)
	{
		case EUpscalerProviderKind::Linear:
			AddLinearUpscalePass(graph, inputColor, resolvedColor, outputExtent);
			return resolvedColor;
		case EUpscalerProviderKind::NvidiaDlss:
		{
			const UpscalerPassResources inputs{
				.InputColor = inputColor,
				.OutputColor = resolvedColor,
				.Depth = resources.Transient.GBuffer.DeviceZ,
				.MotionVectors = resources.Transient.GBuffer.MotionVector,
				.Exposure = resources.Transient.Exposure
			};
			AddNvidiaDlssUpscalePass(graph, settings.RenderExtent, outputExtent, imageProviders, inputs);
			return resolvedColor;
		}
		default:
			throw Diagnostics::Error("Scene upscaling graph construction received an invalid provider.");
	}
}
