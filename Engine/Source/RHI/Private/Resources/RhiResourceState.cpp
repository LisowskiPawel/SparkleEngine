#include "RHI/Public/Resources/RhiResourceState.h"

const char* ResourceStateToString(RhiResourceState state) noexcept
{
	switch (state)
	{
		case RhiResourceState::Undefined:
			return "Undefined";
		case RhiResourceState::Common:
			return "Common";
		case RhiResourceState::RenderTarget:
			return "RenderTarget";
		case RhiResourceState::DepthWrite:
			return "DepthWrite";
		case RhiResourceState::DepthRead:
			return "DepthRead";
		case RhiResourceState::ShaderResource:
			return "ShaderResource";
		case RhiResourceState::UnorderedAccess:
			return "UnorderedAccess";
		case RhiResourceState::RayTracingAccelerationStructure:
			return "RayTracingAccelerationStructure";
		case RhiResourceState::RhiRayTracingShaderTable:
			return "RhiRayTracingShaderTable";
		case RhiResourceState::CopySource:
			return "CopySource";
		case RhiResourceState::CopyDest:
			return "CopyDest";
		case RhiResourceState::Present:
			return "Present";
		default:
			return "Unknown";
	}
}
