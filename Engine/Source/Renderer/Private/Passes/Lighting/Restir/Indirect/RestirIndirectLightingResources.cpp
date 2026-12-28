// The targets indirect lighting is written to, one per surface lobe.

#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingResources.h"

#include "FrameGraph/FrameGraph.h"

#include <array>

static FrameGraphTextureHandle CreateIndirectLightingTexture(FrameGraph& graph, const char* name, RenderViewportExtent sceneExtent)
{
	auto indirectLightingTexture = graph.CreateTexture({.Name = name, .Extent = sceneExtent, .Format = PixelFormat::R32G32B32A32_Float, .ClearColor = {0.0f, 0.0f, 0.0f, 0.0f}});
	return indirectLightingTexture;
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
