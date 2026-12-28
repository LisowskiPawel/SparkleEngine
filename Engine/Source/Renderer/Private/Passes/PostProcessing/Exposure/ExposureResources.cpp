// The exposure a frame is displayed with, and the adapted exposure the next frame continues from.

#include "Passes/PostProcessing/Exposure/ExposureResources.h"

#include "FrameGraph/FrameGraph.h"

ExposureTextures CreateExposureTextures(FrameGraph& graph, const PooledResourceRef& history)
{
	ExposureTextures textures;
	FrameGraphTextureDesc desc{.name = "Exposure", .extent = {1u, 1u}, .format = PixelFormat::R32G32B32A32_Float};
	textures.Exposure = graph.CreateTexture(desc);
	desc.name = "ExposureHistory";
	textures.Adapted = graph.CreateTexture(desc);
	desc.name = "PreviousExposure";
	textures.bPreviousValid = IsHistoryValid(history, desc);
	textures.Previous = textures.bPreviousValid ? graph.RegisterExternalTexture(history, desc.name) : graph.CreateTexture(desc);
	return textures;
}
