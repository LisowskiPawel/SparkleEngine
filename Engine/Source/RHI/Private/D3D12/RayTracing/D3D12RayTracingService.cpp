#include "D3D12/RayTracing/D3D12RayTracingService.h"

#include "Core/Public/Diagnostics/Error.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/RayTracing/D3D12RayTracingShaderTable.h"
#include "Validation/RhiValidation.h"

#include <algorithm>

static_assert(sizeof(RhiRayTracingInstanceDesc) == sizeof(D3D12_RAYTRACING_INSTANCE_DESC));
static_assert(offsetof(RhiRayTracingInstanceDesc, AccelerationStructure) == offsetof(D3D12_RAYTRACING_INSTANCE_DESC, AccelerationStructure));
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::TriangleFacingCullDisable) == D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceOpaque) == D3D12_RAYTRACING_INSTANCE_FLAG_FORCE_OPAQUE);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceNonOpaque) == D3D12_RAYTRACING_INSTANCE_FLAG_FORCE_NON_OPAQUE);

D3D12RayTracingService::D3D12RayTracingService(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resourceService) noexcept :
	m_device(device),
	m_memoryAllocator(memoryAllocator),
	m_resourceService(resourceService)
{
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12RayTracingService::QueryPrebuildInfo(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs) const noexcept
{
	D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO nativeInfo{};
	m_device.GetNativeDevice()->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &nativeInfo);
	return {
		.ResultDataMaxSizeInBytes = nativeInfo.ResultDataMaxSizeInBytes,
		.ScratchDataSizeInBytes = nativeInfo.ScratchDataSizeInBytes,
		.UpdateScratchDataSizeInBytes = nativeInfo.UpdateScratchDataSizeInBytes
	};
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12RayTracingService::GetBlasPrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	if (!m_device.GetRayTracingCapabilities().bSupportsAccelerationStructure || !RhiValidation::IsRayTracingGeometryDescUsable(geometry))
	{
		return {};
	}
	const auto nativeGeometry = D3D12TypeConversions::BuildTriangleGeometry(geometry);
	const auto inputs = D3D12TypeConversions::BuildBlasInputs(nativeGeometry);
	return QueryPrebuildInfo(inputs);
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12RayTracingService::GetTlasPrebuildInfo(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) const noexcept
{
	if (!m_device.GetRayTracingCapabilities().bSupportsAccelerationStructure)
	{
		return {};
	}
	const auto mode = HasFlag(buildFlags, RhiTlasBuildFlags::AllowUpdate) ? RhiTlasBuildMode::BuildAllowUpdate : RhiTlasBuildMode::Build;
	const auto inputs = D3D12TypeConversions::BuildTlasInputs((std::max)(instanceCount, 1u), mode);
	return QueryPrebuildInfo(inputs);
}

RhiOwnedResourceHandle D3D12RayTracingService::CreateUnorderedAccessBuffer(std::uint64_t sizeInBytes, std::uint64_t alignment, D3D12_RESOURCE_STATES state, std::wstring_view debugName) noexcept
{
	if (!RhiValidation::IsRayTracingBufferSizeUsable(sizeInBytes, alignment))
	{
		return {};
	}
	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(sizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
	return {m_memoryAllocator.CreateResource(desc, state, RhiMemoryResidencyClass::DeviceLocal, debugName).release()};
}

RhiOwnedResourceHandle D3D12RayTracingService::CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const auto alignment = m_device.GetRayTracingCapabilities().ScratchBufferByteAlignment;
	return CreateUnorderedAccessBuffer(sizeInBytes, alignment, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, debugName.empty() ? L"RayTracingScratch" : debugName);
}

RhiOwnedResourceHandle D3D12RayTracingService::CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType, std::wstring_view debugName)
{
	const auto alignment = m_device.GetRayTracingCapabilities().AccelerationStructureByteAlignment;
	const auto structureName = debugName.empty() ? L"RayTracingAccelerationStructure" : debugName;
	return CreateUnorderedAccessBuffer(sizeInBytes, alignment, D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, structureName);
}

std::unique_ptr<RhiRayTracingShaderTable> D3D12RayTracingService::CreateRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc)
{
	if (!m_device.GetRayTracingCapabilities().bSupportsRayTracingPipeline)
	{
		throw Diagnostics::Error("D3D12 ray-tracing shader-table creation requires complete pipeline readiness.");
	}
	return std::make_unique<D3D12RayTracingShaderTable>(m_device, m_resourceService, desc);
}
