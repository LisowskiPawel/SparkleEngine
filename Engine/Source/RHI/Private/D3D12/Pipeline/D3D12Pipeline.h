// Creates D3D12 graphics and compute pipelines from their neutral descriptions.

#pragma once

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

#include <d3d12.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Device;

class D3D12Pipeline final : public RhiPipeline
{
public:
	D3D12Pipeline(D3D12Device& device, const RhiGraphicsPipelineDesc& desc);
	D3D12Pipeline(D3D12Device& device, const RhiComputePipelineDesc& desc);

	D3D12Pipeline(const D3D12Pipeline&) = delete;
	D3D12Pipeline& operator=(const D3D12Pipeline&) = delete;

	D3D12_PRIMITIVE_TOPOLOGY GetPrimitiveTopology() const noexcept { return m_primitiveTopology; }

	const ComPtr<ID3D12PipelineState>& Get() const noexcept { return m_pso; }

private:
	void HandlePsoCreateFailure(HRESULT hr) const noexcept;

	D3D12Device& m_device;
	ComPtr<ID3D12PipelineState> m_pso;
	D3D12_PRIMITIVE_TOPOLOGY m_primitiveTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
};
