// The targets direct lighting is written to, one per surface lobe.

#include "Passes/Lighting/Restir/Direct/RestirDirectLightingResources.h"

#include "FrameGraph/FrameGraph.h"

#include <array>

static FrameGraphTextureHandle CreateDirectLightingTexture(FrameGraph& graph, const char* name, RenderViewportExtent sceneExtent)
{
	auto directLightingTexture = graph.CreateTexture({.Name = name, .Extent = sceneExtent, .Format = PixelFormat::R32G32B32A32_Float, .ClearColor = {0.0f, 0.0f, 0.0f, 0.0f}});
	return directLightingTexture;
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
