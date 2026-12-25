#pragma once

#include "RHI/Public/RHIAPI.h"

#include <cstdint>

enum class RhiResourceState : std::uint8_t
{
	Undefined,
	Common,
	RenderTarget,
	DepthWrite,
	DepthRead,
	ShaderResource,
	UnorderedAccess,
	RayTracingAccelerationStructure,
	RhiRayTracingShaderTable,
	CopySource,
	CopyDest,
	Present,

	Count
};

SPARKLE_RHI_API const char* ResourceStateToString(RhiResourceState state) noexcept;
