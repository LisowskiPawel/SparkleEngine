#pragma once

#include "Pipeline/RasterPassRenderState.h"

#include <array>
#include <cstdint>

struct GraphicsAttachmentSignature final
{
	std::array<PixelFormat, 8> ColorFormats = {};
	std::uint32_t ColorCount = 0;
	PixelFormat DepthStencilAttachmentFormat = PixelFormat::Unknown;
	std::uint8_t SampleCount = 1;

	bool operator==(const GraphicsAttachmentSignature& other) const noexcept;
};

struct GraphicsPipelineRequest final
{
	RhiBlendState Blend = {};
	RhiRasterizerState Rasterizer = {};
	RhiDepthState Depth = {};
	RhiStencilState Stencil = {};
	RhiPrimitiveTopology PrimitiveTopology = RhiPrimitiveTopology::TriangleList;
	RhiVertexInputDeclaration VertexInput = {};
	GraphicsAttachmentSignature Attachments = {};

	bool operator==(const GraphicsPipelineRequest&) const noexcept = default;
};

GraphicsPipelineRequest BuildGraphicsPipelineRequest(
    const RasterPassRenderState& passState,
    const RhiRasterizerState& rasterizer,
    RhiPrimitiveTopology primitiveTopology,
    const RhiVertexInputDeclaration& vertexInput,
    const GraphicsAttachmentSignature& attachments) noexcept;

GraphicsPipelineDesc BuildGraphicsPipelineDesc(
    const GraphicsPipelineRequest& request,
    const RenderBindingLayout& bindingLayout,
    const ResolvedShader& vertexShader,
    const ResolvedShader& pixelShader,
    const wchar_t* debugName) noexcept;
