// What a pass does with one graph resource; pass order, resource states and lifetimes all follow from these declarations.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Resources/RhiResourceState.h"

#include <cstdint>

enum class ResourceUsage : std::uint8_t
{
	RenderTarget,
	DepthWrite,
	ShaderRead,
	UnorderedAccess,
	AccelerationStructureRead,
	AccelerationStructureBuild,
	RayTracingShaderTableRead,
	CopySource,
	CopyDest,
};

struct PassResourceDeclaration final
{
	FrameGraphResourceHandle Handle = {};
	ResourceUsage Usage = ResourceUsage::ShaderRead;
};

RhiResourceState GetRequiredState(ResourceUsage usage) noexcept;
bool WritesResource(ResourceUsage usage) noexcept;
