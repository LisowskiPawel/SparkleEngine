// The targets indirect lighting is written to, one per surface lobe.

#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingResources.h"

#include "FrameGraph/FrameGraph.h"

#include <array>

static FrameGraphTextureHandle CreateIndirectLightingTexture(FrameGraph& graph, const char* name, RenderViewportExtent sceneExtent)
{
	return graph.CreateTexture({.name = name, .extent = sceneExtent, .format = PixelFormat::R32G32B32A32_Float, .clearColor = {0.0f, 0.0f, 0.0f, 0.0f}});
}

IndirectLightingTextures CreateIndirectLightingTextures(FrameGraph& graph, RenderViewportExtent sceneExtent)
{
	IndirectLightingTextures lighting;
	lighting.Diffuse = CreateIndirectLightingTexture(graph, "IndirectDiffuse", sceneExtent);
	lighting.Specular = CreateIndirectLightingTexture(graph, "IndirectSpecular", sceneExtent);

	// The composite reads these even when indirect lighting is switched off.
	graph.ClearColorAttachments("IndirectLightingTargetClear", std::array{lighting.Diffuse, lighting.Specular});
	return lighting;
}
