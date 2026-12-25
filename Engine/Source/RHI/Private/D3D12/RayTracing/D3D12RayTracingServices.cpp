#include "D3D12/RayTracing/D3D12RayTracingServices.h"

#include "Core/Public/Diagnostics/Error.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/RayTracing/D3D12RayTracingShaderTable.h"
#include "Validation/RhiContract.h"

#include <algorithm>

static_assert(sizeof(RhiRayTracingInstanceDesc) == sizeof(D3D12_RAYTRACING_INSTANCE_DESC));
static_assert(offsetof(RhiRayTracingInstanceDesc, AccelerationStructure) == offsetof(D3D12_RAYTRACING_INSTANCE_DESC, AccelerationStructure));
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::TriangleFacingCullDisable) == D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceOpaque) == D3D12_RAYTRACING_INSTANCE_FLAG_FORCE_OPAQUE);
static_assert(static_cast<int>(RhiRayTracingInstanceFlags::ForceNonOpaque) == D3D12_RAYTRACING_INSTANCE_FLAG_FORCE_NON_OPAQUE);

D3D12RayTracingServices::D3D12RayTracingServices(D3D12Rhi& rhi, D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resourceService) noexcept :
	m_rhi(rhi),
	m_memoryAllocator(memoryAllocator),
	m_resourceService(resourceService)
{
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12RayTracingServices::QueryPrebuildInfo(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs) const noexcept
{
	D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO nativeInfo{};
	m_rhi.GetDevice()->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &nativeInfo);
	return {
		.ResultDataMaxSizeInBytes = nativeInfo.ResultDataMaxSizeInBytes,
		.ScratchDataSizeInBytes = nativeInfo.ScratchDataSizeInBytes,
		.UpdateScratchDataSizeInBytes = nativeInfo.UpdateScratchDataSizeInBytes
	};
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12RayTracingServices::GetBottomLevelAccelerationStructurePrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	if (!m_rhi.GetRayTracingCapabilities().bSupportsAccelerationStructure || !RhiContract::IsRayTracingGeometryDescUsable(geometry))
	{
		return {};
	}
	const auto nativeGeometry = D3D12TypeConversions::BuildTriangleGeometry(geometry);
	const auto inputs = D3D12TypeConversions::BuildBlasInputs(nativeGeometry);
	return QueryPrebuildInfo(inputs);
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12RayTracingServices::GetTlasPrebuildInfo(std::uint32_t instanceCount, ERhiTlasBuildFlags buildFlags) const noexcept
{
	if (!m_rhi.GetRayTracingCapabilities().bSupportsAccelerationStructure)
	{
		return {};
	}
	const auto mode = HasFlag(buildFlags, ERhiTlasBuildFlags::AllowUpdate) ? ERhiTlasBuildMode::BuildAllowUpdate : ERhiTlasBuildMode::Build;
	const auto inputs = D3D12TypeConversions::BuildTlasInputs((std::max)(instanceCount, 1u), mode);
	return QueryPrebuildInfo(inputs);
}

RhiOwnedResourceHandle D3D12RayTracingServices::CreateUnorderedAccessBuffer(std::uint64_t sizeInBytes, std::uint64_t alignment, D3D12_RESOURCE_STATES state, std::wstring_view debugName) noexcept
{
	if (!RhiContract::IsRayTracingBufferSizeUsable(sizeInBytes, alignment))
	{
		return {};
	}
	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(sizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
	return {m_memoryAllocator.CreateResource(desc, state, RhiMemoryResidencyClass::DeviceLocal, debugName).release()};
}

RhiOwnedResourceHandle D3D12RayTracingServices::CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const auto alignment = m_rhi.GetRayTracingCapabilities().ScratchBufferByteAlignment;
	return CreateUnorderedAccessBuffer(sizeInBytes, alignment, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, debugName.empty() ? L"RayTracingScratch" : debugName);
}

RhiOwnedResourceHandle D3D12RayTracingServices::CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, ERhiRayTracingAccelerationStructureType, std::wstring_view debugName)
{
	const auto alignment = m_rhi.GetRayTracingCapabilities().AccelerationStructureByteAlignment;
	const auto structureName = debugName.empty() ? L"RayTracingAccelerationStructure" : debugName;
	return CreateUnorderedAccessBuffer(sizeInBytes, alignment, D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, structureName);
}

std::unique_ptr<RayTracingShaderTable> D3D12RayTracingServices::CreateRayTracingShaderTable(const RayTracingShaderTableDesc& desc)
{
	if (!m_rhi.GetRayTracingCapabilities().bSupportsRayTracingPipeline)
	{
		throw Diagnostics::Error("D3D12 ray-tracing shader-table creation requires complete pipeline readiness.");
	}
	return std::make_unique<D3D12RayTracingShaderTable>(m_rhi, m_resourceService, desc);
}
