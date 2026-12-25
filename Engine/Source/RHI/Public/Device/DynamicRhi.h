#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <memory>

class RhiCaptureService;
class RhiDescriptorService;
class RhiImGuiRenderer;
class RhiBindingLayout;
class RhiPipeline;
class RhiPresentationService;
class RhiRayTracingPipeline;
class RhiRayTracingService;
class RhiResourceService;
class RhiUploadService;
struct RhiBindingLayoutDesc;
struct RhiComputePipelineDesc;
struct RhiGraphicsPipelineDesc;
struct RhiRayTracingPipelineDesc;

class SPARKLE_RHI_API DynamicRhi
{
public:
	virtual ~DynamicRhi() noexcept;

	DynamicRhi(const DynamicRhi&) = delete;
	DynamicRhi& operator=(const DynamicRhi&) = delete;
	DynamicRhi(DynamicRhi&&) = delete;
	DynamicRhi& operator=(DynamicRhi&&) = delete;

	const RhiCapabilities& GetCapabilities() const noexcept { return m_capabilities; }
	virtual std::uint32_t GetCurrentFrameIndex() const noexcept = 0;

	virtual std::unique_ptr<RhiBindingLayout> CreateBindingLayout(const RhiBindingLayoutDesc& desc) = 0;
	virtual std::unique_ptr<RhiPipeline> CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc) = 0;
	virtual std::unique_ptr<RhiPipeline> CreateComputePipeline(const RhiComputePipelineDesc& desc) = 0;
	virtual std::unique_ptr<RhiRayTracingPipeline> CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc) = 0;

	RhiResourceService& GetResourceService() noexcept { return *m_resourceService; }
	const RhiResourceService& GetResourceService() const noexcept { return *m_resourceService; }
	RhiDescriptorService& GetDescriptorService() noexcept { return *m_descriptorService; }
	const RhiDescriptorService& GetDescriptorService() const noexcept { return *m_descriptorService; }
	RhiUploadService& GetUploadService() noexcept { return *m_uploadService; }
	const RhiUploadService& GetUploadService() const noexcept { return *m_uploadService; }
	RhiRayTracingService& GetRayTracingService() noexcept { return *m_rayTracingService; }
	const RhiRayTracingService& GetRayTracingService() const noexcept { return *m_rayTracingService; }
	RhiNativeDeviceQueueInterop GetNativeDeviceQueue() const noexcept { return m_nativeDeviceQueue; }
	NativeTextureViewInfo GetNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept;
	RhiCaptureService& GetCaptureService() noexcept { return *m_captureService; }
	RhiPresentationService& GetPresentationService() noexcept { return *m_presentationService; }
	const RhiPresentationService& GetPresentationService() const noexcept { return *m_presentationService; }
	RhiImGuiRenderer& GetImGuiRenderer() noexcept { return *m_imguiRenderer; }

protected:
	DynamicRhi() noexcept;

	RhiCapabilities m_capabilities;
	RhiNativeDeviceQueueInterop m_nativeDeviceQueue;
	// Native services are destroyed before the resource and descriptor owners they borrow.
	std::unique_ptr<RhiResourceService> m_resourceService;
	std::unique_ptr<RhiDescriptorService> m_descriptorService;
	std::unique_ptr<RhiUploadService> m_uploadService;
	std::unique_ptr<RhiRayTracingService> m_rayTracingService;
	std::unique_ptr<RhiPresentationService> m_presentationService;
	std::unique_ptr<RhiCaptureService> m_captureService;
	std::unique_ptr<RhiImGuiRenderer> m_imguiRenderer;
};
