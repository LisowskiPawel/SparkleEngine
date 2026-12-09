#include "PCH.h"
#include "Frame/Graph/ViewportFrameProductExports.h"

#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Viewport/ViewportFrameProducts.h"

static void ExportRequestedTexture(FrameGraphBuilder& builder, FrameGraphTextureHandle& texture, bool bRequested, const char* name) noexcept
{
	if (!bRequested)
	{
		texture = {};
	}
	if (texture.IsValid())
	{
		builder.ExportTexture(texture, name);
	}
}

void ExportViewportFrameProducts(FrameGraphBuilder& builder, RenderOutputFlags requestedOutputs, ViewportFrameProducts& products) noexcept
{
	ExportRequestedTexture(builder, products.FinalColorLdr, true, "Viewport.FinalColorLdr");
	ExportRequestedTexture(builder, products.SceneDepth, HasAnyRenderOutputFlags(requestedOutputs, RenderOutputFlags::SceneDepth), "Viewport.SceneDepth");
	ExportRequestedTexture(builder, products.Normals, HasAnyRenderOutputFlags(requestedOutputs, RenderOutputFlags::Normals), "Viewport.Normals");
	ExportRequestedTexture(builder, products.Radiance, HasAnyRenderOutputFlags(requestedOutputs, RenderOutputFlags::Radiance), "Viewport.Radiance");
}
