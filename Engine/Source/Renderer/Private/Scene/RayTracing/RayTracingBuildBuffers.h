#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"

class DynamicRhi;

struct RayTracingBuildBuffers final
{
	RhiOwnedResourceHandle Scratch;
	RhiOwnedResourceHandle Structure;

	bool Prepare(DynamicRhi& hardware, RhiRayTracingAccelerationStructureType type, std::uint64_t scratchBytes, std::uint64_t structureBytes) noexcept;
	void Release(DynamicRhi& hardware) noexcept;

private:
	std::uint64_t m_scratchCapacity = 0;
	std::uint64_t m_structureCapacity = 0;
};
