#include "PCH.h"
#include "Pipeline/GraphicsPipelineMaterialization.h"

#include <algorithm>

bool GraphicsAttachmentSignature::operator==(const GraphicsAttachmentSignature& other) const noexcept
{
	if (ColorCount != other.ColorCount || DepthStencilAttachmentFormat != other.DepthStencilAttachmentFormat || SampleCount != other.SampleCount)
	{
		return false;
	}
	if (ColorCount > ColorFormats.size())
	{
		return ColorFormats == other.ColorFormats;
	}
	return std::equal(ColorFormats.begin(), ColorFormats.begin() + ColorCount, other.ColorFormats.begin());
}

GraphicsPipelineRequest BuildGraphicsPipelineRequest(
    const RasterPassRenderState& passState,
    const RhiRasterizerState& rasterizer,
    RhiPrimitiveTopology primitiveTopology,
    const RhiVertexInputDeclaration& vertexInput,
    const GraphicsAttachmentSignature& attachments) noexcept
{
	return GraphicsPipelineRequest{
	    .Blend = passState.GetBlend(),
	    .Rasterizer = rasterizer,
	    .Depth = passState.GetDepth(),
	    .Stencil = passState.GetStencil(),
	    .PrimitiveTopology = primitiveTopology,
	    .VertexInput = vertexInput,
	    .Attachments = attachments};
}

GraphicsPipelineDesc BuildGraphicsPipelineDesc(
    const GraphicsPipelineRequest& request,
    const RenderBindingLayout& bindingLayout,
    const ResolvedShader& vertexShader,
    const ResolvedShader& pixelShader,
    const wchar_t* debugName) noexcept
{
	return GraphicsPipelineDesc{
	    .BindingLayout = &bindingLayout,
	    .VertexShader = &vertexShader,
	    .PixelShader = &pixelShader,
	    .Blend = request.Blend,
	    .Rasterizer = request.Rasterizer,
	    .Depth = request.Depth,
	    .Stencil = request.Stencil,
	    .PrimitiveTopology = request.PrimitiveTopology,
	    .VertexInput = request.VertexInput,
	    .ColorAttachmentFormats = request.Attachments.ColorFormats,
	    .ColorAttachmentCount = request.Attachments.ColorCount,
	    .DepthStencilAttachmentFormat = request.Attachments.DepthStencilAttachmentFormat,
	    .SampleCount = request.Attachments.SampleCount,
	    .DebugName = debugName};
}
