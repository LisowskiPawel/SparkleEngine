// Checks a raster pass's pipeline state against its attachments and completes it with their formats.

#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Error.h"

static PixelFormat GetAttachmentFormat(const FrameGraphTextureDesc& desc, bool bDepthStencil)
{
	const bool bInvalidFormat = desc.Format == PixelFormat::Unknown || desc.bDepthStencil != bDepthStencil;
	if (bInvalidFormat)
	{
		throw Diagnostics::Error("Raster attachment '" + desc.Name + "' has an incompatible graph texture description.");
	}

	return desc.Format;
}

// The RHI validates the completed state when it creates the pipeline.
RhiGraphicsPipelineDesc FrameGraph::ResolveRasterPipelineState(const FrameGraphRenderTargetBindings& attachments, RhiGraphicsPipelineDesc pipeline) const
{
	pipeline.ColorAttachmentCount = attachments.ColorCount;

	for (std::uint32_t index = 0; index < attachments.ColorCount; ++index)
	{
		const FrameGraphTextureDesc& desc = m_resources[attachments.Colors[index].Handle.Index].TextureDesc;
		pipeline.ColorAttachmentFormats[index] = GetAttachmentFormat(desc, false);
	}

	if (attachments.bHasDepthStencil)
	{
		const FrameGraphTextureDesc& desc = m_resources[attachments.DepthStencil.Handle.Index].TextureDesc;
		pipeline.DepthStencilAttachmentFormat = GetAttachmentFormat(desc, true);
	}

	return pipeline;
}
