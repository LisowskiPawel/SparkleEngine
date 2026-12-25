#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Capture/RhiCaptureService.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Resources/RhiResourceService.h"
#include "RHI/Public/Resources/RhiUploadService.h"
#include "RHI/Public/Device/RhiImGuiRenderer.h"

DynamicRhi::DynamicRhi() noexcept = default;
DynamicRhi::~DynamicRhi() noexcept = default;

NativeTextureViewInfo DynamicRhi::GetNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept
{
	return m_descriptorService->ResolveNativeTextureViewInfo(view, resource, state);
}
