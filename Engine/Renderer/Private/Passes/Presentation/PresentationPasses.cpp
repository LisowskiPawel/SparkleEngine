#include "../../PCH.h"
#include "Passes/Presentation/PresentationPasses.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "FrameGraph/Builder/FrameGraphCopyPasses.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/Presentation/Display/ToneMapping.h"
#include "Passes/Presentation/Display/OutputEncoding.h"

void AddPresentationPasses(
    FrameGraphBuilder& builder,
    const RenderFrame& frame,
    const RenderFrameGraphSettings& settings,
    FrameGraphTextureHandle resolvedSceneColor,
    RenderFrameGraphResources& resources)
{
	if (resources.ViewportProducts.Progress.State == ViewportRenderProgressState::Unavailable)
	{
		return;
	}

	FrameGraphTextureHandle displayLinearColor = resolvedSceneColor;
	if (IsSceneColorHdr(frame.View.viewMode))
	{
		displayLinearColor = AddToneMappingPass(builder, settings.OutputExtent, frame.View.displaySettings.ToneMapper, resolvedSceneColor, resources.Transient.Exposure);
	}

	const FrameGraphTextureHandle encodedColor = AddOutputEncodingPass(builder, settings.OutputExtent, displayLinearColor);
	if (settings.PresentationTarget == FramePresentationTarget::BackBuffer)
	{
		FrameGraphCopyPasses::AddTextureCopy(builder, "CopyEncodedColorToBackBuffer", resources.BackBuffer, encodedColor);
	}
	resources.ViewportProducts.FinalColorLdr = encodedColor;
}
