// What a pass does with one graph resource; pass order, resource states and lifetimes all follow from these declarations.

#include "FrameGraph/PassResourceDeclaration.h"

#include <cassert>

RhiResourceState GetRequiredState(ResourceUsage usage) noexcept
{
	switch (usage)
	{
		case ResourceUsage::RenderTarget:
			return RhiResourceState::RenderTarget;
		case ResourceUsage::DepthWrite:
			return RhiResourceState::DepthWrite;
		case ResourceUsage::ShaderRead:
			return RhiResourceState::ShaderResource;
		case ResourceUsage::UnorderedAccess:
			return RhiResourceState::UnorderedAccess;
		case ResourceUsage::AccelerationStructureRead:
		case ResourceUsage::AccelerationStructureBuild:
			return RhiResourceState::RayTracingAccelerationStructure;
		case ResourceUsage::RayTracingShaderTableRead:
			return RhiResourceState::RayTracingShaderTable;
		case ResourceUsage::CopySource:
			return RhiResourceState::CopySource;
		case ResourceUsage::CopyDest:
			return RhiResourceState::CopyDest;
	}

	assert(false);
	return RhiResourceState::Common;
}

bool WritesResource(ResourceUsage usage) noexcept
{
	switch (usage)
	{
		case ResourceUsage::RenderTarget:
		case ResourceUsage::DepthWrite:
		case ResourceUsage::UnorderedAccess:
		case ResourceUsage::AccelerationStructureBuild:
		case ResourceUsage::CopyDest:
			return true;
		default:
			return false;
	}
}
