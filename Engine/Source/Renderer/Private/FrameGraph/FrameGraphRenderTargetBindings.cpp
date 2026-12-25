#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Error.h"

static void Require(bool bCondition, const char* message)
{
	if (!bCondition)
	{
		throw Diagnostics::Error(message);
	}
}

static const FrameGraphTextureDesc& ResolveAttachment(const FrameGraphResourceRegistry& resources, const FrameGraphAttachmentBinding& attachment, FrameGraphTextureKind kind)
{
	const FrameGraphTextureDesc& desc = resources.GetMetadata(attachment.Handle).textureDesc;
	Require(desc.format != PixelFormat::Unknown && desc.sampleCount != 0, "Raster pass attachment has no valid format or sample count.");
	Require(desc.kind == kind, "Raster attachment has an incompatible graph texture description.");
	return desc;
}

static void ValidateDepthStencilAccess(const FrameGraphAttachmentBinding& attachment, const RhiGraphicsPipelineDesc& pipeline)
{
	if (attachment.DepthStencilAccess == FrameGraphDepthStencilAccess::ReadOnly)
	{
		const bool bPipelineWrites = pipeline.Depth.bDepthWriteEnable || pipeline.Stencil.HasWrites();
		Require(!bPipelineWrites && attachment.Load != FrameGraphAttachmentLoadAction::Clear, "Raster pass writes to a read-only depth-stencil attachment.");
	}
}

RhiGraphicsPipelineDesc FrameGraph::ResolveRasterPipelineState(const FrameGraphRenderTargetBindings& pass, RhiGraphicsPipelineDesc pipeline) const
{
	Require(pass.ColorCount != 0 || pass.bHasDepthStencil, "Raster pass requires at least one graph attachment.");
	Require(pipeline.Depth.IsValid(), "Raster depth writes require depth testing to be enabled.");

	pipeline.ColorAttachmentCount = pass.ColorCount;
	for (std::uint32_t index = 0; index < pass.ColorCount; ++index)
	{
		const FrameGraphTextureDesc& desc = ResolveAttachment(m_resourceRegistry, pass.Colors[index], FrameGraphTextureKind::Color);
		Require(index == 0 || desc.sampleCount == pipeline.SampleCount, "Raster attachments use incompatible sample counts.");
		pipeline.SampleCount = desc.sampleCount;
		pipeline.ColorAttachmentFormats[index] = desc.format;
	}

	if (pass.bHasDepthStencil)
	{
		const FrameGraphTextureDesc& desc = ResolveAttachment(m_resourceRegistry, pass.DepthStencil, FrameGraphTextureKind::DepthStencil);
		Require(pass.ColorCount == 0 || desc.sampleCount == pipeline.SampleCount, "Raster attachments use incompatible sample counts.");
		ValidateDepthStencilAccess(pass.DepthStencil, pipeline);
		pipeline.SampleCount = desc.sampleCount;
		pipeline.DepthStencilAttachmentFormat = desc.format;
	}
	else
	{
		Require(!pipeline.Depth.bDepthEnable && !pipeline.Stencil.bStencilEnable, "Raster depth or stencil state requires a graph depth-stencil attachment.");
	}

	Require(RhiGraphicsPipelineDesc::IsValidSampleCount(pipeline.SampleCount), "Raster pass attachments use an unsupported sample count.");
	return pipeline;
}
