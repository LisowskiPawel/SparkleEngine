#pragma once

#include "../Core/RhiCapabilities.h"
#include "../RHIAPI.h"

#include <cstdint>
#include <memory>

class RhiCaptureService;
class RhiDescriptorService;
class RenderDiagnostics;
class RhiInteropService;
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

	virtual RhiResourceService& GetResourceService() noexcept = 0;
	virtual const RhiResourceService& GetResourceService() const noexcept = 0;
	virtual RhiDescriptorService& GetDescriptorService() noexcept = 0;
	virtual const RhiDescriptorService& GetDescriptorService() const noexcept = 0;
	RhiPipelineService& GetPipelineService() noexcept { return *m_pipelineService; }
	virtual RhiUploadService& GetUploadService() noexcept = 0;
	virtual const RhiUploadService& GetUploadService() const noexcept = 0;
	RhiRayTracingService& GetRayTracingService() noexcept { return *m_rayTracingServices; }
	const RhiRayTracingService& GetRayTracingService() const noexcept { return *m_rayTracingServices; }
	RhiInteropService& GetInteropService() noexcept { return *m_interopService; }
	const RhiInteropService& GetInteropService() const noexcept { return *m_interopService; }
	virtual RhiCaptureService& GetCaptureService() noexcept = 0;
	virtual RenderDiagnostics& GetDiagnostics() noexcept = 0;
	virtual const RenderDiagnostics& GetDiagnostics() const noexcept = 0;
	virtual RhiPresentationService& GetPresentationService() noexcept = 0;
	virtual const RhiPresentationService& GetPresentationService() const noexcept = 0;

protected:
	RenderHardwareInterface() noexcept;

	RhiCapabilities m_capabilities;
	std::unique_ptr<RhiInteropService> m_interopService;
	std::unique_ptr<RhiPipelineService> m_pipelineService;
	std::unique_ptr<RhiRayTracingService> m_rayTracingServices;
};
