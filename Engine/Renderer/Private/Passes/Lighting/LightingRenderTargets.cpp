#include "Passes/Lighting/LightingRenderTargets.h"

#include "Frame/Graph/RenderFrameGraphFormats.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Formats/PixelFormat.h"

#include <string>

static FrameGraphTextureHandle CreateLightingTexture(FrameGraph& graph, const char* name, RenderViewportExtent sceneExtent, PixelFormat format)
{
	FrameGraphTextureDesc desc = FrameGraphTextureDesc::CreateColor(name, sceneExtent.Width, sceneExtent.Height, format);
	desc.clearColor = {0.0f, 0.0f, 0.0f, 0.0f};
	return graph.CreateTexture(desc);
}

LightingReservoirTextures CreateLightingReservoirTextures(FrameGraph& graph, RenderViewportExtent extent, std::string_view name)
{
	auto desc = FrameGraphTextureDesc::CreateColor(std::string(name) + "Sample", extent.Width, extent.Height, PixelFormat::R32G32B32A32_Float);
	const auto sample = graph.CreateTexture(desc);
	desc.name = std::string(name) + "Weight";
	return {.Sample = sample, .Weight = graph.CreateTexture(desc)};
}

void CreateDirectLightingRenderTargets(FrameGraph& graph, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	LightingRenderTargets& lighting = resources.Transient.Lighting;
	const PixelFormat radianceFormat = RenderFrameGraphFormats::SceneColor;
	lighting.DirectDiffuse = CreateLightingTexture(graph, "DirectDiffuse", sceneExtent, radianceFormat);
	lighting.DirectSpecular = CreateLightingTexture(graph, "DirectSpecular", sceneExtent, radianceFormat);
	lighting.DirectSubsurface = CreateLightingTexture(graph, "DirectSubsurface", sceneExtent, radianceFormat);
}

void CreateIndirectLightingRenderTargets(FrameGraph& graph, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	LightingRenderTargets& lighting = resources.Transient.Lighting;
	const PixelFormat radianceFormat = RenderFrameGraphFormats::SceneColor;
	lighting.IndirectDiffuse = CreateLightingTexture(graph, "IndirectDiffuse", sceneExtent, radianceFormat);
	lighting.IndirectSpecular = CreateLightingTexture(graph, "IndirectSpecular", sceneExtent, radianceFormat);
}
