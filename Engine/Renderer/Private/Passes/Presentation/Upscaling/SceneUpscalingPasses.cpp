#include "../../../PCH.h"
#include "Passes/Presentation/Upscaling/SceneUpscalingPasses.h"

#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Frame/Graph/RenderFrameGraphFormats.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/Presentation/Upscaling/LinearUpscale.h"
#include "Upscaling/NvidiaDlss/NvidiaDlssUpscale.h"
#include "Upscaling/UpscalerPass.h"
#include "Upscaling/UpscalerSettings.h"

FrameGraphTextureHandle AddSceneUpscalingPass(
    FrameGraphBuilder& builder,
    const RenderFrameGraphSettings& settings,
    SceneUpscalingMethod method,
    FrameGraphTextureHandle inputColor,
    RendererImageProviderStack& imageProviders,
    const RenderFrameGraphResources& resources)
{
	const RenderViewportExtent outputExtent = settings.OutputExtent;
	const FrameGraphTextureDesc resolvedColorDesc = FrameGraphTextureDesc::CreateColor("ResolvedSceneColor", outputExtent.Width, outputExtent.Height, RenderFrameGraphFormats::SceneColor);
	const FrameGraphTextureHandle resolvedColor = builder.CreateTexture(resolvedColorDesc);

	const EUpscalerProviderKind provider = method == SceneUpscalingMethod::Linear ? EUpscalerProviderKind::Linear : CVarUpscalerProvider.Get();
	switch (provider)
	{
		case EUpscalerProviderKind::Linear:
			AddLinearUpscalePass(builder, inputColor, resolvedColor, outputExtent);
			return resolvedColor;
		case EUpscalerProviderKind::NvidiaDlss:
		{
			const UpscalerPassResources inputs{
			    .InputColor = inputColor,
			    .OutputColor = resolvedColor,
			    .Depth = resources.Transient.GBuffer.DeviceZ,
			    .MotionVectors = resources.Transient.GBuffer.MotionVector,
			    .Exposure = resources.Transient.Exposure};
			AddNvidiaDlssUpscalePass(builder, settings.RenderExtent, outputExtent, imageProviders, inputs);
			return resolvedColor;
		}
		default:
			throw Diagnostics::Error("Scene upscaling graph construction received an invalid provider.");
	}
}
