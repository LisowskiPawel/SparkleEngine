#include "../../PCH.h"
#include "Passes/Lighting/LightingRenderTargets.h"

#include "Frame/Graph/RenderFrameGraphFormats.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Formats/PixelFormat.h"

#include <string>

static FrameGraphTextureHandle CreateLightingTexture(FrameGraphBuilder& builder, const char* name, RenderViewportExtent sceneExtent, PixelFormat format)
{
	FrameGraphTextureDesc desc = FrameGraphTextureDesc::CreateColor(name, sceneExtent.Width, sceneExtent.Height, format);
	desc.clearColor = {0.0f, 0.0f, 0.0f, 0.0f};
	return builder.CreateTexture(desc);
}

LightingReservoirTextures CreateLightingReservoirTextures(FrameGraphBuilder& builder, RenderViewportExtent extent, std::string_view name)
{
	auto desc = FrameGraphTextureDesc::CreateColor(std::string(name) + "Sample", extent.Width, extent.Height, PixelFormat::R32G32B32A32_Float);
	const auto sample = builder.CreateTexture(desc);
	desc.name = std::string(name) + "Weight";
	return {.Sample = sample, .Weight = builder.CreateTexture(desc)};
}

void CreateDirectLightingRenderTargets(FrameGraphBuilder& builder, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	LightingRenderTargets& lighting = resources.Transient.Lighting;
	const PixelFormat radianceFormat = RenderFrameGraphFormats::SceneColor;
	lighting.DirectDiffuse = CreateLightingTexture(builder, "DirectDiffuse", sceneExtent, radianceFormat);
	lighting.DirectSpecular = CreateLightingTexture(builder, "DirectSpecular", sceneExtent, radianceFormat);
	lighting.DirectSubsurface = CreateLightingTexture(builder, "DirectSubsurface", sceneExtent, radianceFormat);
}

void CreateIndirectLightingRenderTargets(FrameGraphBuilder& builder, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	LightingRenderTargets& lighting = resources.Transient.Lighting;
	const PixelFormat radianceFormat = RenderFrameGraphFormats::SceneColor;
	lighting.IndirectDiffuse = CreateLightingTexture(builder, "IndirectDiffuse", sceneExtent, radianceFormat);
	lighting.IndirectSpecular = CreateLightingTexture(builder, "IndirectSpecular", sceneExtent, radianceFormat);
}
