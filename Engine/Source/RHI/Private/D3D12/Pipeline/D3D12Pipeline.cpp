// Creates D3D12 graphics and compute pipelines from their neutral descriptions.

#include "PCH.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"
#include "RHI/Public/Shaders/ResolvedShader.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Validation/RhiValidation.h"

#include <span>
#include <string>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_pipelineLogger, "RHI.D3D12.Pipeline");

static D3D12_CULL_MODE ToD3D12CullMode(RhiCullMode cullMode) noexcept
{
	switch (cullMode)
	{
		case RhiCullMode::None:
			return D3D12_CULL_MODE_NONE;
		case RhiCullMode::Front:
			return D3D12_CULL_MODE_FRONT;
		case RhiCullMode::Back:
			return D3D12_CULL_MODE_BACK;
	}

	Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, "D3D12 received an unsupported cull mode.");
}

static BOOL ToD3D12FrontCounterClockwise(RhiFrontFaceWinding winding) noexcept
{
	switch (winding)
	{
		case RhiFrontFaceWinding::Clockwise:
			return FALSE;
		case RhiFrontFaceWinding::CounterClockwise:
			return TRUE;
	}

	Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, "D3D12 received an unsupported front-face winding.");
}

static D3D12_FILL_MODE ToD3D12FillMode(RhiFillMode fillMode) noexcept
{
	switch (fillMode)
	{
		case RhiFillMode::Solid:
			return D3D12_FILL_MODE_SOLID;
		case RhiFillMode::Wireframe:
			return D3D12_FILL_MODE_WIREFRAME;
	}

	Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, "D3D12 received an unsupported fill mode.");
}

static D3D12_PRIMITIVE_TOPOLOGY_TYPE ToD3D12PrimitiveTopologyType(RhiPrimitiveTopology topology) noexcept
{
	switch (topology)
	{
		case RhiPrimitiveTopology::TriangleList:
			return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	}

	Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, "D3D12 received an unsupported primitive topology.");
}

static DXGI_FORMAT ToD3D12VertexFormat(RhiVertexElementFormat format) noexcept
{
	switch (format)
	{
		case RhiVertexElementFormat::Float2:
			return DXGI_FORMAT_R32G32_FLOAT;
		case RhiVertexElementFormat::Float4:
			return DXGI_FORMAT_R32G32B32A32_FLOAT;
		case RhiVertexElementFormat::Float3:
			return DXGI_FORMAT_R32G32B32_FLOAT;
	}

	Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, "D3D12 received an unsupported vertex element format.");
}

static const char* ToD3D12Semantic(RhiVertexSemantic semantic) noexcept
{
	switch (semantic)
	{
		case RhiVertexSemantic::TexCoord:
			return "TEXCOORD";
		case RhiVertexSemantic::Normal:
			return "NORMAL";
		case RhiVertexSemantic::Tangent:
			return "TANGENT";
		case RhiVertexSemantic::Color:
			return "COLOR";
		case RhiVertexSemantic::Position:
			return "POSITION";
	}

	Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, "D3D12 received an unsupported vertex semantic.");
}

static std::vector<D3D12_INPUT_ELEMENT_DESC> BuildVertexInput(const RhiVertexInputDeclaration& declaration)
{
	std::vector<D3D12_INPUT_ELEMENT_DESC> result;
	result.reserve(declaration.ElementCount);
	for (const RhiVertexInputElement& element : std::span(declaration.Elements).first(declaration.ElementCount))
	{
		result.push_back(
			D3D12_INPUT_ELEMENT_DESC{
				ToD3D12Semantic(element.Semantic),
				element.SemanticIndex,
				ToD3D12VertexFormat(element.Format),
				element.Binding,
				element.OffsetInBytes,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
				0u});
	}

	return result;
}

static D3D12_SHADER_BYTECODE ResolveD3D12ShaderStage(const ResolvedShader* resolvedShader, std::string_view pipelineName)
{
	const bool bInvalidShader = resolvedShader == nullptr || !resolvedShader->IsValid();
	if (bInvalidShader)
	{
		return {};
	}

	const ResolvedShader& shader = *resolvedShader;
	const bool bNotDxil = shader.Entry->BinaryFormat != ShaderBinaryFormat::Dxil;
	if (bNotDxil)
	{
		const auto shaderStagePrefix = GetShaderStagePrefix(shader.Entry->Stage);
		const auto failureMessage = std::format("Pipeline '{}' received non-DXIL code for shader stage '{}'", pipelineName, shaderStagePrefix);
		Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, failureMessage);
	}

	const ShaderBytecode bytecode = shader.GetBytecode();
	const bool bBytecodeValid = bytecode.IsValid();
	if (!bBytecodeValid)
	{
		const auto shaderStagePrefix = GetShaderStagePrefix(shader.Entry->Stage);
		const auto failureMessage = std::format("Pipeline '{}' has invalid cooked shader bytecode for stage '{}'", pipelineName, shaderStagePrefix);
		Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, failureMessage);
	}

	const D3D12_SHADER_BYTECODE nativeCode{.pShaderBytecode = bytecode.Data, .BytecodeLength = bytecode.Size};
	return nativeCode;
}

static D3D12_RASTERIZER_DESC BuildRasterizationState(const RhiRasterizerState& rasterizer) noexcept
{
	D3D12_RASTERIZER_DESC rasterizationState = {
		.FillMode = ToD3D12FillMode(rasterizer.FillMode),
		.CullMode = ToD3D12CullMode(rasterizer.CullMode),
		.FrontCounterClockwise = ToD3D12FrontCounterClockwise(rasterizer.FrontFaceWinding),
		.DepthClipEnable = rasterizer.bDepthClipEnable ? TRUE : FALSE};
	return rasterizationState;
}

static D3D12_DEPTH_STENCIL_DESC BuildDepthStencilState(const RhiDepthState& depth) noexcept
{
	CD3DX12_DEPTH_STENCIL_DESC state(D3D12_DEFAULT);
	state.DepthEnable = depth.bDepthEnable ? TRUE : FALSE;
	state.DepthWriteMask = depth.bDepthWriteEnable ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
	state.DepthFunc = D3D12TypeConversions::ToComparisonFunc(depth.DepthFunc);
	return state;
}

static D3D12_BLEND_DESC BuildBlendState(RhiBlendMode blend) noexcept
{
	CD3DX12_BLEND_DESC state(D3D12_DEFAULT);
	const bool bIsAddOverTransmitted = blend == RhiBlendMode::AddOverTransmitted;
	if (bIsAddOverTransmitted)
	{
		D3D12_RENDER_TARGET_BLEND_DESC& target = state.RenderTarget[0];
		target.BlendEnable = TRUE;
		target.SrcBlend = D3D12_BLEND_ONE;
		target.DestBlend = D3D12_BLEND_SRC1_COLOR;
		target.SrcBlendAlpha = D3D12_BLEND_ZERO;
		target.DestBlendAlpha = D3D12_BLEND_ONE;
	}

	return state;
}

static D3D12_GRAPHICS_PIPELINE_STATE_DESC BuildGraphicsState(
	const RhiGraphicsPipelineDesc& desc,
	std::span<const D3D12_INPUT_ELEMENT_DESC> vertexLayout,
	D3D12_SHADER_BYTECODE vertexShader,
	D3D12_SHADER_BYTECODE pixelShader)
{
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	psoDesc.InputLayout.NumElements = static_cast<UINT>(vertexLayout.size());
	psoDesc.InputLayout.pInputElementDescs = vertexLayout.data();

	const auto* bindingLayout = static_cast<const D3D12BindingLayout*>(desc.BindingLayout);
	psoDesc.pRootSignature = bindingLayout != nullptr ? bindingLayout->GetRootSignature() : nullptr;

	psoDesc.VS = vertexShader;
	psoDesc.PS = pixelShader;

	psoDesc.PrimitiveTopologyType = ToD3D12PrimitiveTopologyType(desc.PrimitiveTopology);
	psoDesc.RasterizerState = BuildRasterizationState(desc.Rasterizer);
	psoDesc.BlendState = BuildBlendState(desc.Blend);
	psoDesc.DepthStencilState = BuildDepthStencilState(desc.Depth);

	psoDesc.NumRenderTargets = desc.ColorAttachmentCount;

	for (std::uint32_t renderTargetIndex = 0; renderTargetIndex < desc.ColorAttachmentCount; ++renderTargetIndex)
	{
		psoDesc.RTVFormats[renderTargetIndex] = D3D12TypeConversions::ToDxgiFormat(desc.ColorAttachmentFormats[renderTargetIndex]);
	}

	psoDesc.DSVFormat = D3D12TypeConversions::ToDxgiFormat(desc.DepthStencilAttachmentFormat);

	psoDesc.SampleMask = UINT_MAX;
	psoDesc.SampleDesc.Count = desc.SampleCount;

	return psoDesc;
}

D3D12Pipeline::D3D12Pipeline(D3D12Device& device, const RhiGraphicsPipelineDesc& desc) :
	m_device(device),
	m_primitiveTopology(D3D12TypeConversions::ToPrimitiveTopology(desc.PrimitiveTopology))
{
	RhiValidation::ValidateGraphicsPipelineDesc(desc);
	const std::string pipelineName = desc.DebugName != nullptr ? Strings::ToNarrow(desc.DebugName) : "RHI_GraphicsPipeline";
	const D3D12_SHADER_BYTECODE vertexShader = ResolveD3D12ShaderStage(desc.VertexShader, pipelineName);
	const D3D12_SHADER_BYTECODE pixelShader = ResolveD3D12ShaderStage(desc.PixelShader, pipelineName);

	const std::vector<D3D12_INPUT_ELEMENT_DESC> vertexLayout = BuildVertexInput(desc.VertexInput);
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = BuildGraphicsState(desc, vertexLayout, vertexShader, pixelShader);

	HRESULT hr = m_device.GetNativeDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(m_pso.ReleaseAndGetAddressOf()));
	const bool bHrFailed = FAILED(hr);
	if (bHrFailed)
	{
		HandlePsoCreateFailure(hr);
	}

	m_pso->SetName(desc.DebugName);
}

D3D12Pipeline::D3D12Pipeline(D3D12Device& device, const RhiComputePipelineDesc& desc) :
	m_device(device)
{
	RhiValidation::ValidateComputePipelineDesc(desc);
	D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc = {};
	const std::string pipelineName = desc.DebugName != nullptr ? Strings::ToNarrow(desc.DebugName) : "RHI_ComputePipeline";
	const D3D12_SHADER_BYTECODE computeShader = ResolveD3D12ShaderStage(desc.ComputeShader, pipelineName);
	const auto* bindingLayout = static_cast<const D3D12BindingLayout*>(desc.BindingLayout);
	psoDesc.pRootSignature = bindingLayout != nullptr ? bindingLayout->GetRootSignature() : nullptr;
	psoDesc.CS = computeShader;

	HRESULT hr = m_device.GetNativeDevice()->CreateComputePipelineState(&psoDesc, IID_PPV_ARGS(m_pso.ReleaseAndGetAddressOf()));
	const bool bHrFailed = FAILED(hr);
	if (bHrFailed)
	{
		HandlePsoCreateFailure(hr);
	}

	m_pso->SetName(desc.DebugName);
}

void D3D12Pipeline::HandlePsoCreateFailure(HRESULT hr) const noexcept
{
	m_device.LogCrashDiagnostics();
	const std::string failureMessage = std::format("D3D12 pipeline creation failed with HRESULT 0x{:08X}.", static_cast<std::uint32_t>(hr));
	Diagnostics::Fatal(g_pipelineLogger, __FILE__, __LINE__, failureMessage);
}
