// Sizes acceleration structures and creates the memory they and their builds use.

#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <memory>
#include <string_view>

struct GpuAllocationRecord;
struct RhiCapabilities;

// Without ray-tracing support, or for a description it cannot build, sizes are zero and resources are null.
class SPARKLE_RHI_API RhiAccelerationStructureAllocator
{
public:
	virtual ~RhiAccelerationStructureAllocator() noexcept;

	RhiAccelerationStructureAllocator(const RhiAccelerationStructureAllocator&) = delete;
	RhiAccelerationStructureAllocator& operator=(const RhiAccelerationStructureAllocator&) = delete;
	RhiAccelerationStructureAllocator(RhiAccelerationStructureAllocator&&) = delete;
	RhiAccelerationStructureAllocator& operator=(RhiAccelerationStructureAllocator&&) = delete;

	RhiRayTracingAccelerationStructurePrebuildInfo GetBlasPrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept;
	RhiRayTracingAccelerationStructurePrebuildInfo GetTlasPrebuildInfo(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) const noexcept;
	RhiOwnedResourceHandle CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName);
	RhiOwnedResourceHandle CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName);

protected:
	explicit RhiAccelerationStructureAllocator(const RhiCapabilities& capabilities) noexcept;

private:
	virtual RhiRayTracingAccelerationStructurePrebuildInfo QueryBlasSizes(const RhiRayTracingGeometryDesc& geometry) const noexcept = 0;
	virtual RhiRayTracingAccelerationStructurePrebuildInfo QueryTlasSizes(std::uint32_t instanceCount, RhiTlasBuildMode buildMode) const noexcept = 0;
	virtual std::unique_ptr<GpuAllocationRecord> CreateScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName) = 0;
	virtual std::unique_ptr<GpuAllocationRecord> CreateAccelerationStructure(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName) = 0;

	bool CanCreateBuffer(std::uint64_t sizeInBytes, std::uint64_t alignmentInBytes) const noexcept;

	const RhiCapabilities& m_capabilities;
};
