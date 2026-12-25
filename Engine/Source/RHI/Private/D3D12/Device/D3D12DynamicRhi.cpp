#include "D3D12/Device/D3D12DynamicRhi.h"

#include "D3D12/Capture/D3D12CaptureService.h"
#include "D3D12/Device/D3D12Capabilities.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Presentation/D3D12SwapChain.h"
#include "D3D12/Descriptors/D3D12DescriptorService.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"
#include "D3D12/RayTracing/D3D12RayTracingService.h"
#include "D3D12/Resources/D3D12ResourceService.h"
#include "D3D12/Resources/D3D12UploadService.h"
#include "D3D12/UI/D3D12ImGuiRenderer.h"
#include "D3D12/Presentation/D3D12PresentationService.h"

#include <d3d12.h>
#include <utility>

D3D12DynamicRhi::D3D12DynamicRhi(
	D3D12Device& device,
	D3D12GpuMemoryAllocator& memoryAllocator,
	D3D12DescriptorHeaps& descriptorHeapManager,
	D3D12SwapChain& swapChain) noexcept :
	m_device(&device)
{
	auto descriptors = std::make_unique<D3D12DescriptorService>(device, descriptorHeapManager, m_capabilities);
	const NativeGraphicsDeviceHandle nativeDevice{device.GetNativeDevice().Get()};
	const NativeGraphicsQueueHandle graphicsQueue{device.GetCommandQueue().Get()};
	m_nativeDeviceQueue = {.BackendApi = RhiBackendApi::D3D12, .Device = nativeDevice, .GraphicsQueue = graphicsQueue};
	auto resources = std::make_unique<D3D12ResourceService>(device, memoryAllocator, m_capabilities);
	m_uploadService = std::make_unique<D3D12UploadService>(memoryAllocator, *resources);
	m_captureService = std::make_unique<D3D12CaptureService>(device, memoryAllocator, *resources);
	m_presentationService = std::make_unique<D3D12PresentationService>(swapChain, *descriptors);

	m_rayTracingService = std::make_unique<D3D12RayTracingService>(device, memoryAllocator, *resources);

	m_capabilities = BuildD3D12Capabilities(device, swapChain);
	m_imguiRenderer = std::make_unique<D3D12ImGuiRenderer>(device, swapChain, *descriptors);
	m_descriptorService = std::move(descriptors);
	m_resourceService = std::move(resources);
}

D3D12DynamicRhi::~D3D12DynamicRhi() noexcept = default;

RhiRecordingResourceLifetime* D3D12DynamicRhi::BeginResourceTracking(RhiResourceHandle resource, bool bCoordinatorRecording) noexcept
{
	return m_device->GetMemoryAllocator().RetainRecordingResource(resource, bCoordinatorRecording);
}

std::uint32_t D3D12DynamicRhi::GetCurrentFrameIndex() const noexcept
{
	return m_device->GetCurrentFrameIndex();
}

std::unique_ptr<RhiBindingLayout> D3D12DynamicRhi::CreateBindingLayout(const RhiBindingLayoutDesc& desc)
{
	return CompileD3D12BindingLayout(*m_device, desc);
}

std::unique_ptr<RhiPipeline> D3D12DynamicRhi::CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc)
{
	return std::make_unique<D3D12Pipeline>(*m_device, desc);
}

std::unique_ptr<RhiPipeline> D3D12DynamicRhi::CreateComputePipeline(const RhiComputePipelineDesc& desc)
{
	return std::make_unique<D3D12Pipeline>(*m_device, desc);
}

std::unique_ptr<RhiRayTracingPipeline> D3D12DynamicRhi::CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc)
{
	return std::make_unique<D3D12RayTracingPipeline>(*m_device, desc);
}

void D3D12DynamicRhi::WaitForIdle() noexcept
{
	m_device->WaitForIdle();
	static_cast<D3D12ResourceService&>(GetResourceService()).DrainCompletedResourceReleases();
}

D3D12_GPU_DESCRIPTOR_HANDLE D3D12DynamicRhi::ResolveDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle) const noexcept
{
	return static_cast<const D3D12DescriptorService&>(GetDescriptorService()).GetDescriptorTableGpuHandle(tableHandle);
}
