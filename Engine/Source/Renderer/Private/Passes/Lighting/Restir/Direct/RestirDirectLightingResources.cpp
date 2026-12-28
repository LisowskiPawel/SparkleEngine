// The targets direct lighting is written to, one per surface lobe.

#include "Passes/Lighting/Restir/Direct/RestirDirectLightingResources.h"

#include "FrameGraph/FrameGraph.h"

#include <array>

static FrameGraphTextureHandle CreateDirectLightingTexture(FrameGraph& graph, const char* name, RenderViewportExtent sceneExtent)
{
	return graph.CreateTexture({.name = name, .extent = sceneExtent, .format = PixelFormat::R32G32B32A32_Float, .clearColor = {0.0f, 0.0f, 0.0f, 0.0f}});
}

DirectLightingTextures CreateDirectLightingTextures(FrameGraph& graph, RenderViewportExtent sceneExtent)
{
	DirectLightingTextures lighting;
	lighting.Diffuse = CreateDirectLightingTexture(graph, "DirectDiffuse", sceneExtent);
	lighting.Specular = CreateDirectLightingTexture(graph, "DirectSpecular", sceneExtent);
	lighting.Subsurface = CreateDirectLightingTexture(graph, "DirectSubsurface", sceneExtent);

	// The composite reads these even when direct lighting is switched off.
	graph.ClearColorAttachments("DirectLightingTargetClear", std::array{lighting.Diffuse, lighting.Specular, lighting.Subsurface});
	return lighting;
}
