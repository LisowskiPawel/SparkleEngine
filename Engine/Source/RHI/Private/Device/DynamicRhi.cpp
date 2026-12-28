// The engine's entry point to the GPU: owns the services of the active backend and creates its pipelines.

#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Readback/RhiReadbackService.h"
#include "RHI/Public/Resources/RhiResourceService.h"
#include "RHI/Public/Resources/RhiUploadService.h"
#include "RHI/Public/UI/ImGuiRendererBackend.h"

DynamicRhi::DynamicRhi() noexcept = default;
DynamicRhi::~DynamicRhi() noexcept = default;

NativeTextureViewInfo DynamicRhi::GetNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept
{
	auto nativeTextureViewInfo = m_descriptorService->ResolveNativeTextureViewInfo(view, resource, state);
	return nativeTextureViewInfo;
}
