#pragma once

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

#include <cstdint>
#include <span>
#include <d3d12.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Device;

class D3D12Pipeline final : public RhiPipeline
{
public:
	D3D12Pipeline(D3D12Device& device, const RhiGraphicsPipelineDesc& desc);
	D3D12Pipeline(D3D12Device& device, const RhiComputePipelineDesc& desc);

	~D3D12Pipeline() noexcept;

	D3D12Pipeline(const D3D12Pipeline&) = delete;
	D3D12Pipeline& operator=(const D3D12Pipeline&) = delete;

	D3D12_PRIMITIVE_TOPOLOGY GetPrimitiveTopology() const noexcept { return m_primitiveTopology; }

	const ComPtr<ID3D12PipelineState>& Get() const noexcept { return m_pso; }

private:
	void HandlePsoCreateFailure(HRESULT hr) const noexcept;

	void SetStreamOutput(D3D12_GRAPHICS_PIPELINE_STATE_DESC& psoDesc) noexcept;
	void SetRasterizerState(D3D12_GRAPHICS_PIPELINE_STATE_DESC& psoDesc, const RhiRasterizerState& rasterizer) noexcept;
	void SetRenderTargetBlendState(D3D12_GRAPHICS_PIPELINE_STATE_DESC& psoDesc, const RhiBlendState& blend, std::uint32_t colorAttachmentCount) noexcept;
	void SetDepthTestState(D3D12_GRAPHICS_PIPELINE_STATE_DESC& psoDesc, const RhiDepthState& depthDesc) noexcept;
	void SetStencilTestState(D3D12_GRAPHICS_PIPELINE_STATE_DESC& psoDesc, const RhiStencilState& stencilDesc) noexcept;
	D3D12_GRAPHICS_PIPELINE_STATE_DESC BuildGraphicsState(
		const RhiGraphicsPipelineDesc& desc,
		std::span<const D3D12_INPUT_ELEMENT_DESC> vertexLayout,
		D3D12_SHADER_BYTECODE vertexShader,
		D3D12_SHADER_BYTECODE pixelShader);
	void Create(const RhiGraphicsPipelineDesc& desc);
	void Create(const RhiComputePipelineDesc& desc);

private:
	D3D12Device& m_device;
	ComPtr<ID3D12PipelineState> m_pso = nullptr;
	D3D12_PRIMITIVE_TOPOLOGY m_primitiveTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
};
