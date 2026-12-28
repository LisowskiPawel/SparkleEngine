// The engine's entry point to the GPU: owns the services of the active backend and creates its pipelines.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <memory>

class ImGuiRendererBackend;
class RhiBindingLayout;
class RhiDescriptorService;
class RhiPipeline;
class RhiPresentationService;
class RhiRayTracingPipeline;
class RhiRayTracingService;
class RhiReadbackService;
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

	NativeTextureViewInfo GetNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept;

	RhiReadbackService& GetReadbackService() noexcept { return *m_readbackService; }

	RhiPresentationService& GetPresentationService() noexcept { return *m_presentationService; }

	const RhiPresentationService& GetPresentationService() const noexcept { return *m_presentationService; }

	ImGuiRendererBackend& GetImGuiRendererBackend() noexcept { return *m_imguiRendererBackend; }

protected:
	DynamicRhi() noexcept;

	RhiCapabilities m_capabilities;

	// Native services are destroyed before the resource and descriptor owners they borrow.
	std::unique_ptr<RhiResourceService> m_resourceService;
	std::unique_ptr<RhiDescriptorService> m_descriptorService;
	std::unique_ptr<RhiUploadService> m_uploadService;
	std::unique_ptr<RhiRayTracingService> m_rayTracingService;
	std::unique_ptr<RhiPresentationService> m_presentationService;
	std::unique_ptr<RhiReadbackService> m_readbackService;
	std::unique_ptr<ImGuiRendererBackend> m_imguiRendererBackend;
};
