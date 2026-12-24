#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <memory>

class RhiCaptureService;
class RhiDescriptorService;
class RenderDiagnostics;
class RhiInteropService;
class RhiImGuiRenderer;
class RhiPipelineService;
class RhiPresentationService;
class RhiRayTracingService;
class RhiResourceService;
class RhiUploadService;

class SPARKLE_RHI_API RenderHardwareInterface
{
public:
	virtual ~RenderHardwareInterface() noexcept;

	RenderHardwareInterface(const RenderHardwareInterface&) = delete;
	RenderHardwareInterface& operator=(const RenderHardwareInterface&) = delete;
	RenderHardwareInterface(RenderHardwareInterface&&) = delete;
	RenderHardwareInterface& operator=(RenderHardwareInterface&&) = delete;

	const RhiCapabilities& GetCapabilities() const noexcept { return m_capabilities; }
	virtual std::uint32_t GetCurrentFrameIndex() const noexcept = 0;

	RhiResourceService& GetResourceService() noexcept { return *m_resourceService; }
	const RhiResourceService& GetResourceService() const noexcept { return *m_resourceService; }
	RhiDescriptorService& GetDescriptorService() noexcept { return *m_descriptorService; }
	const RhiDescriptorService& GetDescriptorService() const noexcept { return *m_descriptorService; }
	RhiPipelineService& GetPipelineService() noexcept { return *m_pipelineService; }
	RhiUploadService& GetUploadService() noexcept { return *m_uploadService; }
	const RhiUploadService& GetUploadService() const noexcept { return *m_uploadService; }
	RhiRayTracingService& GetRayTracingService() noexcept { return *m_rayTracingServices; }
	const RhiRayTracingService& GetRayTracingService() const noexcept { return *m_rayTracingServices; }
	RhiInteropService& GetInteropService() noexcept { return *m_interopService; }
	const RhiInteropService& GetInteropService() const noexcept { return *m_interopService; }
	RhiCaptureService& GetCaptureService() noexcept { return *m_captureService; }
	RenderDiagnostics& GetDiagnostics() noexcept { return *m_diagnostics; }
	const RenderDiagnostics& GetDiagnostics() const noexcept { return *m_diagnostics; }
	RhiPresentationService& GetPresentationService() noexcept { return *m_presentationService; }
	const RhiPresentationService& GetPresentationService() const noexcept { return *m_presentationService; }
	RhiImGuiRenderer& GetImGuiRenderer() noexcept { return *m_imguiBackend; }

protected:
	RenderHardwareInterface() noexcept;

	RhiCapabilities m_capabilities;
	// Native services are destroyed before the resource and descriptor owners they borrow.
	std::unique_ptr<RhiResourceService> m_resourceService;
	std::unique_ptr<RhiDescriptorService> m_descriptorService;
	std::unique_ptr<RhiUploadService> m_uploadService;
	std::unique_ptr<RhiPipelineService> m_pipelineService;
	std::unique_ptr<RhiRayTracingService> m_rayTracingServices;
	std::unique_ptr<RhiInteropService> m_interopService;
	std::unique_ptr<RhiPresentationService> m_presentationService;
	std::unique_ptr<RhiCaptureService> m_captureService;
	std::unique_ptr<RenderDiagnostics> m_diagnostics;
	std::unique_ptr<RhiImGuiRenderer> m_imguiBackend;
};
