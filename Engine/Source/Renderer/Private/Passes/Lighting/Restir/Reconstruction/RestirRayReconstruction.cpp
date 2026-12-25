#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstruction.h"

#include "Passes/RenderFrameGraphSettings.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstructionResources.h"
#include "Providers/RendererImageProviderStack.h"
#include "Streamline/RayReconstructionPass.h"

FrameGraphTextureHandle AddRestirRayReconstructionPass(
	FrameGraph& graph,
	const RenderFrameGraphSettings& settings,
	RendererImageProviderStack& imageProviders,
	const RenderFrameGraphResources& resources)
{
	const RayReconstructionPassResources providerInputs = CreateRestirRayReconstructionResources(graph, settings.OutputExtent, resources);

	AddRayReconstructionPass(graph, *imageProviders.GetRayReconstructionProvider(), "DlssRayReconstruction", settings.RenderExtent, settings.OutputExtent, providerInputs);

	return providerInputs.OutputColor;
}
