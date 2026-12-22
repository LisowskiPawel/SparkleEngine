#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Pipeline/RasterPassRenderState.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

static const FrameGraphTextureDesc& ResolveRasterAttachmentDescription(const FrameGraphResourceRegistry& resources, const FrameGraphAttachmentBinding& attachment)
{
	if (attachment.Store == FrameGraphAttachmentStoreAction::Discard)
	{
		throw Diagnostics::Error("Raster attachment discard is not supported by the current graph execution contract.");
	}
	const FrameGraphResourceHandle resource = attachment.Handle.GetResourceHandle();
	if (!resources.IsRegistered(resource))
	{
		throw Diagnostics::Error("Raster pass attachment is not registered in the frame graph.");
	}
	const FrameGraphTextureDesc& desc = resources.GetMetadata(resource).textureDesc;
	if (desc.format == PixelFormat::Unknown || desc.sampleCount == 0)
	{
		throw Diagnostics::Error("Raster pass attachment has no valid format or sample count.");
	}
	return desc;
}

static void ResolveColorCompatibility(FrameGraphRasterPass& result, const FrameGraphResourceRegistry& resources)
{
	for (std::uint32_t index = 0; index < result.ColorCount; ++index)
	{
		const auto& desc = ResolveRasterAttachmentDescription(resources, result.Colors[index]);
		if (desc.kind != FrameGraphTextureKind::Color)
		{
			throw Diagnostics::Error("Raster color attachment has an incompatible graph texture description.");
		}
		if (index == 0)
		{
			result.Compatibility.SampleCount = desc.sampleCount;
		}
		else if (desc.sampleCount != result.Compatibility.SampleCount)
		{
			throw Diagnostics::Error("Raster color attachments use incompatible sample counts.");
		}
		result.Compatibility.ColorFormats[index] = desc.format;
	}
}

static void ResolveDepthStencilCompatibility(FrameGraphRasterPass& result, const RasterPassRenderState& renderState, const FrameGraphResourceRegistry& resources)
{
	if (result.bHasDepthStencil)
	{
		const auto& depthDesc = ResolveRasterAttachmentDescription(resources, result.DepthStencil);
		if (depthDesc.kind != FrameGraphTextureKind::DepthStencil)
		{
			throw Diagnostics::Error("Raster depth-stencil attachment has an incompatible graph texture description.");
		}
		result.Compatibility.DepthStencilAttachmentFormat = depthDesc.format;
		const bool bSampleCountMismatch = result.ColorCount != 0 && depthDesc.sampleCount != result.Compatibility.SampleCount;
		const bool bReadOnlyAttachment = !bSampleCountMismatch && result.DepthStencil.DepthStencilAccess == FrameGraphDepthStencilAccess::ReadOnly;
		const bool bDepthCleared = bReadOnlyAttachment && result.DepthStencil.Load == FrameGraphAttachmentLoadAction::Clear;
		const bool bCheckDepthWrite = bReadOnlyAttachment && !bDepthCleared;
		const bool bDepthWriteEnabled = bCheckDepthWrite && renderState.GetDepth().bDepthWriteEnable;
		const bool bDepthWritten = bDepthCleared || bDepthWriteEnabled;
		const bool bCheckStencilWrite = bReadOnlyAttachment && !bDepthWritten;
		const bool bStencilWritten = bCheckStencilWrite && renderState.GetStencil().HasWrites();
		const bool bDepthInvalid = bSampleCountMismatch || bDepthWritten;
		const bool bAttachmentInvalid = bDepthInvalid || bStencilWritten;

		if (bAttachmentInvalid)
		{
			throw Diagnostics::Error("Raster depth attachment is incompatible with pass depth, stencil, access, load, or sample state.");
		}
		result.Compatibility.SampleCount = depthDesc.sampleCount;
	}
	else if (renderState.GetDepth().bDepthEnable || renderState.GetStencil().bStencilEnable)
	{
		throw Diagnostics::Error("Raster depth or stencil state requires a graph depth-stencil attachment.");
	}
}

static void ValidateRasterPassState(const FrameGraphRasterPass& result, const RasterPassRenderState& renderState)
{
	const bool bDepthValid = renderState.GetDepth().IsValid();
	if (!bDepthValid)
	{
		throw Diagnostics::Error("Raster depth writes require depth testing to be enabled.");
	}
	const bool bSampleCountValid = GraphicsPipelineDesc::IsValidSampleCount(result.Compatibility.SampleCount);
	if (!bSampleCountValid)
	{
		throw Diagnostics::Error("Raster pass attachments use an unsupported sample count.");
	}

	if (result.ColorCount == 0 && !result.bHasDepthStencil)
	{
		throw Diagnostics::Error("Raster pass requires at least one graph attachment.");
	}
}

void FrameGraph::ValidateRasterAttachments(FrameGraphRasterPass& result, const RasterPassRenderState& renderState) const
{
	result.Compatibility.ColorCount = result.ColorCount;
	result.Compatibility.SampleCount = 1;
	ResolveColorCompatibility(result, m_resourceRegistry);
	ResolveDepthStencilCompatibility(result, renderState, m_resourceRegistry);
	ValidateRasterPassState(result, renderState);
}
