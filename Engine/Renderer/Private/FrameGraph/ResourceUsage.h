#pragma once

#include <cstdint>

enum class ResourceUsage : std::uint8_t
{
	RenderTarget,
	DepthRead,
	DepthWrite,
	ShaderRead,
	UnorderedAccess,
	AccelerationStructureRead,
	AccelerationStructureBuild,
	RayTracingShaderTableRead,
	CopySource,
	CopyDest,
};

bool WritesToUsage(ResourceUsage usage) noexcept;
