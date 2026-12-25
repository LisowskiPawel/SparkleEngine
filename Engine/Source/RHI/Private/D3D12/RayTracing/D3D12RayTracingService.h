#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingService.h"

#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <string_view>

class D3D12GpuMemoryAllocator;
class D3D12Device;
class D3D12ResourceService;

class D3D12RayTracingService final : public RhiRayTracingService
{
public:
	D3D12RayTracingService(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resourceService) noexcept;

	RhiRayTracingAccelerationStructurePrebuildInfo GetBlasPrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept override;
	RhiRayTracingAccelerationStructurePrebuildInfo GetTlasPrebuildInfo(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) const noexcept override;
	RhiOwnedResourceHandle CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName) override;
	RhiOwnedResourceHandle CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName) override;
	std::unique_ptr<RhiRayTracingShaderTable> CreateRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc) override;

private:
	RhiRayTracingAccelerationStructurePrebuildInfo QueryPrebuildInfo(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs) const noexcept;
	RhiOwnedResourceHandle CreateUnorderedAccessBuffer(std::uint64_t sizeInBytes, std::uint64_t alignment, D3D12_RESOURCE_STATES state, std::wstring_view debugName) noexcept;

	D3D12Device& m_device;
	D3D12GpuMemoryAllocator& m_memoryAllocator;
	D3D12ResourceService& m_resourceService;
};
