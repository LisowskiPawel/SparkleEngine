// The engine's entry point to the GPU: owns what the active backend allocates from and creates its pipelines.

#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
#include "RHI/Public/Presentation/RhiBackBuffer.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureAllocator.h"
#include "RHI/Public/Resources/RhiResourceAllocator.h"
#include "RHI/Public/Resources/RhiStagingUploader.h"
#include "RHI/Public/UI/ImGuiRendererBackend.h"

DynamicRhi::DynamicRhi(GpuMemoryAllocator& memoryAllocator) noexcept :
	m_memoryAllocator(memoryAllocator)
{
}

DynamicRhi::~DynamicRhi() noexcept = default;

NativeTextureViewInfo DynamicRhi::GetNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept
{
	auto nativeTextureViewInfo = m_descriptorAllocator->ResolveNativeTextureViewInfo(view, resource, state);
	return nativeTextureViewInfo;
}

std::unique_ptr<RhiRayTracingShaderTable> DynamicRhi::CreateRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc)
{
	return std::make_unique<RhiRayTracingShaderTable>(desc, m_capabilities.RayTracing, m_memoryAllocator);
}
