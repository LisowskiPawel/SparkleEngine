// The storage one acceleration structure is built into, with the scratch space its build needs.

#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"

class DynamicRhi;

struct RayTracingBuildBuffers final
{
	RhiOwnedResourceHandle Scratch;
	RhiOwnedResourceHandle Structure;

	// Returns whether the structure storage was replaced, which makes the structure it held unusable for a refit.
	bool Reserve(DynamicRhi& dynamicRhi, RhiRayTracingAccelerationStructureType type, std::uint64_t scratchBytes, std::uint64_t structureBytes) noexcept;

	// For a structure that is never built again. A recorded build keeps the scratch alive until the GPU has finished it.
	void ReleaseScratch(DynamicRhi& dynamicRhi) noexcept;
	void Release(DynamicRhi& dynamicRhi) noexcept;

private:
	std::uint64_t m_scratchCapacity = 0;
	std::uint64_t m_structureCapacity = 0;
};
