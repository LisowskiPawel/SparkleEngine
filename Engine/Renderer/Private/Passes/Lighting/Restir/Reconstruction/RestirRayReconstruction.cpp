#include "PCH.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstruction.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/RenderFrame.h"
#include "RayReconstruction/RayReconstructionSettings.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstructionResources.h"
#include "Providers/RendererImageProviderStack.h"
#include "RayReconstruction/RayReconstructionPass.h"

FrameGraphTextureHandle AddRestirRayReconstructionPass(
    FrameGraphBuilder& builder,
    const RenderFrame& frame,
    RenderViewportExtent sceneExtent,
    RendererImageProviderStack& imageProviders,
    const RenderFrameGraphResources& resources)
{
	if (!ShouldUseRayReconstruction(frame.View.viewMode))
	{
		return resources.Transient.Scene.SceneColor;
	}

	const RayReconstructionPassResources providerInputs = CreateRestirRayReconstructionResources(builder, sceneExtent, resources);

	AddRayReconstructionPass(builder, *imageProviders.GetRayReconstructionProvider(), "DlssRayReconstruction", sceneExtent, sceneExtent, providerInputs);

	return providerInputs.OutputColor;
}
