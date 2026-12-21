#pragma once

#include "Device/RenderHardwareInterface.h"

#include <cstdint>
#include <memory>

class VulkanBackBufferPresentation;
class VulkanUploadService;
class VulkanDescriptorService;
class VulkanGpuMemoryAllocator;
class VulkanImGuiBackend;
class VulkanRenderDeviceServices;
class VulkanResourceService;
class VulkanRhi;
class VulkanSamplerLibrary;
class VulkanSwapChain;
class RhiImGuiRenderer;

class VulkanRenderHardwareInterface final : public RenderHardwareInterface
{
public:
	VulkanRenderHardwareInterface(VulkanRhi& rhi, VulkanSwapChain& swapChain, VulkanGpuMemoryAllocator& memoryAllocator) noexcept;
	~VulkanRenderHardwareInterface() noexcept override;

	VulkanRenderHardwareInterface(const VulkanRenderHardwareInterface&) = delete;
	VulkanRenderHardwareInterface& operator=(const VulkanRenderHardwareInterface&) = delete;
	VulkanRenderHardwareInterface(VulkanRenderHardwareInterface&&) = delete;
	VulkanRenderHardwareInterface& operator=(VulkanRenderHardwareInterface&&) = delete;

	std::uint32_t GetCurrentFrameIndex() const noexcept override;
	RhiResourceService& GetResourceService() noexcept override;
	const RhiResourceService& GetResourceService() const noexcept override;
	RhiDescriptorService& GetDescriptorService() noexcept override;
	const RhiDescriptorService& GetDescriptorService() const noexcept override;
	RhiUploadService& GetUploadService() noexcept override;
	const RhiUploadService& GetUploadService() const noexcept override;
	void WaitForIdle() noexcept;
	RhiCaptureService& GetCaptureService() noexcept override;
	RenderDiagnostics& GetDiagnostics() noexcept override;
	const RenderDiagnostics& GetDiagnostics() const noexcept override;
	RhiPresentationService& GetPresentationService() noexcept override;
	const RhiPresentationService& GetPresentationService() const noexcept override;
	RhiImGuiRenderer& GetImGuiRenderer() noexcept;
	void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept;
	void ResetTransientFrameResources() noexcept;
	void RebuildSwapChainBackBufferViews() noexcept;

private:
	friend class VulkanRenderDeviceServices;

	std::unique_ptr<RhiCaptureService> m_captureService;
	std::unique_ptr<VulkanBackBufferPresentation> m_presentationService;
	std::unique_ptr<VulkanResourceService> m_resourceService;
	VulkanRhi* m_rhi = nullptr;
	std::unique_ptr<VulkanDescriptorService> m_descriptorService;
	std::unique_ptr<VulkanUploadService> m_uploadService;
	std::unique_ptr<VulkanSamplerLibrary> m_samplerLibrary;
	std::unique_ptr<VulkanImGuiBackend> m_imguiBackend;
	std::unique_ptr<RenderDiagnostics> m_diagnostics;
	std::uint32_t m_currentFrameIndex = 0;
};
