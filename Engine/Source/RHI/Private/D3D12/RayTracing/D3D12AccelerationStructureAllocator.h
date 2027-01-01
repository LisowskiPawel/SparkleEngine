// Sizes and creates D3D12 acceleration structures and their scratch memory.

#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureAllocator.h"

class D3D12Device;
class D3D12GpuMemoryAllocator;

class D3D12AccelerationStructureAllocator final : public RhiAccelerationStructureAllocator
{
public:
	D3D12AccelerationStructureAllocator(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;

private:
	RhiRayTracingAccelerationStructurePrebuildInfo QueryBlasSizes(const RhiRayTracingGeometryDesc& geometry) const noexcept override;
	RhiRayTracingAccelerationStructurePrebuildInfo QueryTlasSizes(std::uint32_t instanceCount, RhiTlasBuildMode buildMode) const noexcept override;
	std::unique_ptr<GpuAllocationRecord> CreateScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName) override;
	std::unique_ptr<GpuAllocationRecord> CreateAccelerationStructure(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName) override;

	D3D12Device& m_device;
	D3D12GpuMemoryAllocator& m_memoryAllocator;
};
