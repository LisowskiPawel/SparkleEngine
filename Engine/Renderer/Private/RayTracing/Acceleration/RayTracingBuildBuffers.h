#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"

class RenderCommandList;
class RenderHardwareInterface;

struct RayTracingBuildBuffers final
{
	RhiOwnedResourceHandle Scratch;
	RhiOwnedResourceHandle Structure;

	bool Prepare(RenderHardwareInterface& hardware, ERhiRayTracingAccelerationStructureType type, std::uint64_t scratchBytes, std::uint64_t structureBytes) noexcept;
	void Track(RenderHardwareInterface& hardware, RenderCommandList& commandList) const noexcept;
	void Release(RenderHardwareInterface& hardware) noexcept;

private:
	std::uint64_t m_scratchCapacity = 0;
	std::uint64_t m_structureCapacity = 0;
};
