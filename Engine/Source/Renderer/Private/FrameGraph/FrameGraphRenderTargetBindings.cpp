// Checks a raster pass's pipeline state against its attachments and completes it with their formats.

#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Error.h"

static PixelFormat GetAttachmentFormat(const FrameGraphTextureDesc& desc, bool bDepthStencil)
{
	if (desc.format == PixelFormat::Unknown || desc.bDepthStencil != bDepthStencil)
	{
		throw Diagnostics::Error("Raster attachment '" + desc.name + "' has an incompatible graph texture description.");
	}
	return desc.format;
}

// The RHI validates the completed state when it creates the pipeline.
RhiGraphicsPipelineDesc FrameGraph::ResolveRasterPipelineState(const FrameGraphRenderTargetBindings& attachments, RhiGraphicsPipelineDesc pipeline) const
{
	pipeline.ColorAttachmentCount = attachments.ColorCount;
	for (std::uint32_t index = 0; index < attachments.ColorCount; ++index)
	{
		const FrameGraphTextureDesc& desc = m_resources[attachments.Colors[index].Handle.index].textureDesc;
		pipeline.ColorAttachmentFormats[index] = GetAttachmentFormat(desc, false);
	}
	if (attachments.bHasDepthStencil)
	{
		const FrameGraphTextureDesc& desc = m_resources[attachments.DepthStencil.Handle.index].textureDesc;
		pipeline.DepthStencilAttachmentFormat = GetAttachmentFormat(desc, true);
	}
	return pipeline;
}
