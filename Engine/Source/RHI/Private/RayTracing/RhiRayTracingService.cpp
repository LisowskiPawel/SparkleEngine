// Sizes and creates the memory of acceleration structures and the shader tables of ray-tracing pipelines.

#include "RHI/Public/RayTracing/RhiRayTracingService.h"

#include "Memory/GpuMemoryAllocator.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "Validation/RhiValidation.h"

#include <algorithm>

RhiRayTracingService::RhiRayTracingService(GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	m_memoryAllocator(memoryAllocator),
	m_capabilities(capabilities)
{
}

RhiRayTracingService::~RhiRayTracingService() noexcept = default;

RhiRayTracingAccelerationStructurePrebuildInfo RhiRayTracingService::GetBlasPrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	const bool bBuildable = m_capabilities.RayTracing.bSupportsAccelerationStructure && RhiValidation::IsRayTracingGeometryDescUsable(geometry);
	const auto blasPrebuildInfo = bBuildable ? QueryBlasSizes(geometry) : RhiRayTracingAccelerationStructurePrebuildInfo{};
	return blasPrebuildInfo;
}

RhiRayTracingAccelerationStructurePrebuildInfo RhiRayTracingService::GetTlasPrebuildInfo(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) const noexcept
{
	if (!m_capabilities.RayTracing.bSupportsAccelerationStructure)
	{
		return {};
	}

	const RhiTlasBuildMode mode = HasFlag(buildFlags, RhiTlasBuildFlags::AllowUpdate) ? RhiTlasBuildMode::BuildAllowUpdate : RhiTlasBuildMode::Build;
	auto tlasPrebuildInfo = QueryTlasSizes(std::max(instanceCount, 1u), mode);
	return tlasPrebuildInfo;
}

bool RhiRayTracingService::CanCreateBuffer(std::uint64_t sizeInBytes, std::uint64_t alignmentInBytes) const noexcept
{
	const bool bCreateBuffer = m_capabilities.RayTracing.bSupportsAccelerationStructure && RhiValidation::IsRayTracingBufferSizeUsable(sizeInBytes, alignmentInBytes);
	return bCreateBuffer;
}

RhiOwnedResourceHandle RhiRayTracingService::CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
{
	const bool bCanCreateBuffer = CanCreateBuffer(sizeInBytes, m_capabilities.RayTracing.ScratchBufferByteAlignment);
	if (!bCanCreateBuffer)
	{
		return {};
	}

	const std::wstring_view bufferName = debugName.empty() ? L"RayTracingScratch" : debugName;
	std::unique_ptr<GpuAllocationRecord> buffer = CreateScratchBuffer(sizeInBytes, bufferName);
	auto rayTracingScratchBuffer = ToOwnedResourceHandle(std::move(buffer));
	return rayTracingScratchBuffer;
}

RhiOwnedResourceHandle RhiRayTracingService::CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName)
{
	const bool bCanCreateBuffer = CanCreateBuffer(sizeInBytes, m_capabilities.RayTracing.AccelerationStructureByteAlignment);
	if (!bCanCreateBuffer)
	{
		return {};
	}

	const std::wstring_view structureName = debugName.empty() ? L"RayTracingAccelerationStructure" : debugName;
	std::unique_ptr<GpuAllocationRecord> structure = CreateAccelerationStructure(sizeInBytes, type, structureName);
	auto rayTracingAccelerationStructureBuffer = ToOwnedResourceHandle(std::move(structure));
	return rayTracingAccelerationStructureBuffer;
}

std::unique_ptr<RhiRayTracingShaderTable> RhiRayTracingService::CreateRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc)
{
	auto rayTracingShaderTable = std::make_unique<RhiRayTracingShaderTable>(desc, m_capabilities.RayTracing, m_memoryAllocator);
	return rayTracingShaderTable;
}
