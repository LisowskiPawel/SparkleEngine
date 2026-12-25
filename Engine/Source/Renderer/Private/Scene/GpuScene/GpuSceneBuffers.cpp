#include "Scene/GpuScene/GpuSceneBuffers.h"

#include "Resources/OwnedStructuredBuffer.h"

GpuSceneBufferView GpuSceneBufferView::FromBuffer(const OwnedStructuredBuffer& buffer) noexcept
{
	return {.Resource = buffer.GetResource(), .SizeInBytes = buffer.GetSizeInBytes(), .StrideInBytes = buffer.GetStrideInBytes()};
}

bool GpuSceneBufferView::IsValid() const noexcept
{
	return Resource && SizeInBytes > 0 && StrideInBytes > 0;
}

GpuSceneBufferView::operator bool() const noexcept
{
	return IsValid();
}

bool RenderSceneGpuGeometryBindings::HasSkinningBuffers() const noexcept
{
	return JointMatrices.IsValid() && PreviousJointMatrices.IsValid();
}
