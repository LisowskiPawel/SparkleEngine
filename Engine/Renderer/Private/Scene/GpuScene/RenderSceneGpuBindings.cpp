#include "PCH.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"

#include "Resources/OwnedStructuredBuffer.h"

RenderSceneGpuBufferBinding RenderSceneGpuBufferBinding::FromBuffer(const OwnedStructuredBuffer& buffer) noexcept
{
	return {.Resource = buffer.GetResource(), .SizeInBytes = buffer.GetSizeInBytes(), .StrideInBytes = buffer.GetStrideInBytes()};
}

bool RenderSceneGpuBufferBinding::IsValid() const noexcept
{
	return Resource && SizeInBytes > 0 && StrideInBytes > 0;
}

RenderSceneGpuBufferBinding::operator bool() const noexcept
{
	return IsValid();
}

bool RenderSceneGpuGeometryBindings::HasMeshInstanceBuffers() const noexcept
{
	return MeshInstances.IsValid() && MeshInstanceSlots.IsValid();
}

bool RenderSceneGpuGeometryBindings::HasSkinningBuffers() const noexcept
{
	return JointMatrices.IsValid() && PreviousJointMatrices.IsValid();
}
