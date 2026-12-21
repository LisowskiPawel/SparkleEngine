#pragma once

#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "RayTracing/RhiRayTracingPipelineDesc.h"

#include <memory>

class D3D12Rhi;
class D3D12ResourceService;

class D3D12RayTracingShaderTable final : public RayTracingShaderTable
{
public:
	D3D12RayTracingShaderTable(D3D12Rhi& rhi, D3D12ResourceService& resourceService, const RayTracingShaderTableDesc& desc);
	~D3D12RayTracingShaderTable() noexcept override;

	RhiResourceHandle GetResource() const noexcept override { return RhiResourceHandle{m_allocation != nullptr ? m_allocation->Resource.Get() : nullptr}; }

	D3D12_GPU_VIRTUAL_ADDRESS GetGpuAddress() const noexcept;

private:
	D3D12ResourceService* m_resourceService = nullptr;
	std::unique_ptr<D3D12GpuAllocationRecord> m_allocation;
};
