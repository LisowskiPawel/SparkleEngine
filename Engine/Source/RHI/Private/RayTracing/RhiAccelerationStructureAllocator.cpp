// Sizes acceleration structures and creates the memory they and their builds use.

#include "RHI/Public/RayTracing/RhiAccelerationStructureAllocator.h"

#include "Memory/GpuMemoryAllocator.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "Validation/RhiValidation.h"

#include <algorithm>

RhiAccelerationStructureAllocator::RhiAccelerationStructureAllocator(const RhiCapabilities& capabilities) noexcept :
	m_capabilities(capabilities)
{
}

RhiAccelerationStructureAllocator::~RhiAccelerationStructureAllocator() noexcept = default;

RhiRayTracingAccelerationStructurePrebuildInfo RhiAccelerationStructureAllocator::GetBlasPrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept
{
	const bool bBuildable = m_capabilities.RayTracing.bSupportsAccelerationStructure && RhiValidation::IsRayTracingGeometryDescUsable(geometry);
	const auto blasPrebuildInfo = bBuildable ? QueryBlasSizes(geometry) : RhiRayTracingAccelerationStructurePrebuildInfo{};
	return blasPrebuildInfo;
}

RhiRayTracingAccelerationStructurePrebuildInfo RhiAccelerationStructureAllocator::GetTlasPrebuildInfo(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) const noexcept
{
	if (!m_capabilities.RayTracing.bSupportsAccelerationStructure)
	{
		return {};
	}

	const RhiTlasBuildMode mode = HasFlag(buildFlags, RhiTlasBuildFlags::AllowUpdate) ? RhiTlasBuildMode::BuildAllowUpdate : RhiTlasBuildMode::Build;
	auto tlasPrebuildInfo = QueryTlasSizes(std::max(instanceCount, 1u), mode);
	return tlasPrebuildInfo;
}

bool RhiAccelerationStructureAllocator::CanCreateBuffer(std::uint64_t sizeInBytes, std::uint64_t alignmentInBytes) const noexcept
{
	const bool bCreateBuffer = m_capabilities.RayTracing.bSupportsAccelerationStructure && RhiValidation::IsRayTracingBufferSizeUsable(sizeInBytes, alignmentInBytes);
	return bCreateBuffer;
}

RhiOwnedResourceHandle RhiAccelerationStructureAllocator::CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName)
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

RhiOwnedResourceHandle RhiAccelerationStructureAllocator::CreateRayTracingAccelerationStructureBuffer(
	std::uint64_t sizeInBytes,
	RhiRayTracingAccelerationStructureType type,
	std::wstring_view debugName)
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
