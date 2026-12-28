// Current exposure and the previous exposure, when available.

#include "Passes/PostProcessing/Exposure/ExposureResources.h"

#include "FrameGraph/FrameGraph.h"

ExposureTextures CreateExposureTextures(FrameGraph& graph, const PooledResourceRef& history)
{
	ExposureTextures textures;
	FrameGraphTextureDesc desc{.Name = "Exposure", .Extent = {1u, 1u}, .Format = PixelFormat::R32G32B32A32_Float};
	textures.Current = graph.CreateTexture(desc);
	desc.Name = "PreviousExposure";
	textures.bPreviousValid = IsHistoryValid(history, desc);
	textures.Previous = textures.bPreviousValid ? graph.RegisterExternalTexture(history, desc.Name) : graph.CreateTexture(desc);
	return textures;
}
