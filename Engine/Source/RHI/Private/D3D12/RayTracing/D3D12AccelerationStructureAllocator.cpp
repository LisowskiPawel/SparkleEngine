// Sizes and creates D3D12 acceleration structures and their scratch memory.

#include "D3D12/RayTracing/D3D12AccelerationStructureAllocator.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"

static_assert(sizeof(RhiRayTracingInstanceDesc) == sizeof(D3D12_RAYTRACING_INSTANCE_DESC));
static_assert(offsetof(RhiRayTracingInstanceDesc, AccelerationStructure) == offsetof(D3D12_RAYTRACING_INSTANCE_DESC, AccelerationStructure));
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::TriangleFacingCullDisable) == D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceNonOpaque) == D3D12_RAYTRACING_INSTANCE_FLAG_FORCE_NON_OPAQUE);

D3D12AccelerationStructureAllocator::D3D12AccelerationStructureAllocator(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	RhiAccelerationStructureAllocator(capabilities),
	m_device(device),
	m_memoryAllocator(memoryAllocator)
{
}

static RhiRayTracingAccelerationStructurePrebuildInfo QueryPrebuildInfo(D3D12Device& device, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs) noexcept
{
	D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO nativeInfo{};
	device.GetNativeDevice()->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &nativeInfo);

	RhiRayTracingAccelerationStructurePrebuildInfo queryPrebuildInfo = {
		.ResultDataMaxSizeInBytes = nativeInfo.ResultDataMaxSizeInBytes,
		.ScratchDataSizeInBytes = nativeInfo.ScratchDataSizeInBytes,
		.UpdateScratchDataSizeInBytes = nativeInfo.UpdateScratchDataSizeInBytes};
	return queryPrebuildInfo;
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12AccelerationStructureAllocator::QueryBlasSizes(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	const auto nativeGeometry = D3D12TypeConversions::BuildTriangleGeometry(geometry);
	const auto inputs = D3D12TypeConversions::BuildBlasInputs(nativeGeometry);
	auto queryBlasSizes = QueryPrebuildInfo(m_device, inputs);
	return queryBlasSizes;
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12AccelerationStructureAllocator::QueryTlasSizes(std::uint32_t instanceCount, RhiTlasBuildMode buildMode) const noexcept
{
	const auto inputs = D3D12TypeConversions::BuildTlasInputs(instanceCount, buildMode);
	auto queryTlasSizes = QueryPrebuildInfo(m_device, inputs);
	return queryTlasSizes;
}

std::unique_ptr<GpuAllocationRecord> D3D12AccelerationStructureAllocator::CreateScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(sizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
	auto scratchBuffer = m_memoryAllocator.CreateBuffer(desc, RhiMemoryResidencyClass::DeviceLocal, debugName);
	return scratchBuffer;
}

std::unique_ptr<GpuAllocationRecord> D3D12AccelerationStructureAllocator::CreateAccelerationStructure(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType, std::wstring_view debugName)
{
	auto accelerationStructure = m_memoryAllocator.CreateAccelerationStructure(sizeInBytes, debugName);
	return accelerationStructure;
}
