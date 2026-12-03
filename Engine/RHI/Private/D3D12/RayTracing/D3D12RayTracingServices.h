#pragma once

#include "D3D12/RayTracing/D3D12TlasServices.h"
#include "RayTracing/RhiRayTracingService.h"

#include <memory>
#include <cstdint>
#include <string_view>

class D3D12GpuMemoryAllocator;
class D3D12Rhi;
class D3D12ResourceService;

class D3D12RayTracingServices final : public RhiRayTracingService
{
public:
	D3D12RayTracingServices(D3D12Rhi& rhi, D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resourceService) noexcept;

	RhiTlasService& GetTlasService() noexcept override;
	const RhiTlasService& GetTlasService() const noexcept override;
	RhiRayTracingAccelerationStructurePrebuildInfo GetBottomLevelAccelerationStructurePrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept override;
	RhiOwnedResourceHandle CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName) override;
	RhiOwnedResourceHandle CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, ERhiRayTracingAccelerationStructureType type, std::wstring_view debugName) override;
	std::unique_ptr<RayTracingShaderTable> CreateRayTracingShaderTable(const RayTracingShaderTableDesc& desc) override;

private:
	D3D12Rhi* m_rhi = nullptr;

	D3D12GpuMemoryAllocator* m_memoryAllocator = nullptr;
	D3D12ResourceService* m_resourceService = nullptr;
	D3D12TlasServices m_tlasServices;
};
