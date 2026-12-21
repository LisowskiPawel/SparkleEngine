#include "D3D12/D3D12RenderHardwareInterface.h"

#include "D3D12/Capture/D3D12TextureReadback.h"
#include "Diagnostics/RhiDiagnostics.h"
#include "D3D12/Device/D3D12Capabilities.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/SwapChain/D3D12SwapChain.h"
#include "D3D12/Diagnostics/D3D12RenderDiagnostics.h"
#include "D3D12/Descriptors/D3D12DescriptorService.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"
#include "D3D12/RayTracing/D3D12RayTracingServices.h"
#include "D3D12/Resources/D3D12ResourceService.h"
#include "D3D12/Resources/D3D12UploadService.h"
#include "D3D12/UI/D3D12ImGuiBackend.h"
#include "D3D12/SwapChain/D3D12BackBufferPresentation.h"
#include "Interop/RhiInteropService.h"
#include "Pipeline/RhiPipelineServiceAdapter.h"

#include <d3d12.h>
#include <utility>

D3D12RenderHardwareInterface::D3D12RenderHardwareInterface(
	D3D12Rhi& rhi,
	D3D12GpuMemoryAllocator& memoryAllocator,
	D3D12DescriptorHeapManager& descriptorHeapManager,
	D3D12SwapChain& swapChain) noexcept :
	m_rhi(&rhi)
{
	m_pipelineService = std::make_unique<RhiPipelineServiceAdapter<D3D12Rhi, D3D12Pipeline, D3D12RayTracingPipeline, CompileD3D12BindingLayout>>(rhi);
	auto descriptors = std::make_unique<D3D12DescriptorService>(rhi, descriptorHeapManager, m_capabilities);
	const NativeGraphicsDeviceHandle device{rhi.GetDevice().Get()};
	const NativeGraphicsQueueHandle graphicsQueue{rhi.GetCommandQueue().Get()};
	m_interopService = std::make_unique<RhiInteropService>(ERhiBackendApi::D3D12, device, graphicsQueue, *descriptors);
	auto resources = std::make_unique<D3D12ResourceService>(rhi, memoryAllocator, m_capabilities);
	m_uploadService = std::make_unique<D3D12UploadService>(memoryAllocator, *resources);
	m_captureService = std::make_unique<D3D12TextureReadback>(rhi, memoryAllocator, *resources);
	m_presentationService = std::make_unique<D3D12BackBufferPresentation>(swapChain, *descriptors);

	m_rayTracingServices = std::make_unique<D3D12RayTracingServices>(rhi, memoryAllocator, *resources);

	m_diagnostics = CreateD3D12RenderDiagnostics(rhi, swapChain.GetMaximumFramesInFlight());
	m_capabilities = BuildD3D12Capabilities(rhi, swapChain);
	m_imguiBackend = std::make_unique<D3D12ImGuiBackend>(rhi, swapChain, *descriptors);
	m_descriptorService = std::move(descriptors);
	m_resourceService = std::move(resources);
}

D3D12RenderHardwareInterface::~D3D12RenderHardwareInterface() noexcept = default;

RhiRecordingResourceLifetime* D3D12RenderHardwareInterface::BeginResourceTracking(RhiResourceHandle resource, bool bCoordinatorRecording) noexcept
{
	return static_cast<D3D12ResourceService&>(GetResourceService()).BeginResourceTracking(resource, bCoordinatorRecording);
}

std::uint32_t D3D12RenderHardwareInterface::GetCurrentFrameIndex() const noexcept
{
	return m_rhi->GetCurrentFrameIndex();
}

void D3D12RenderHardwareInterface::WaitForIdle() noexcept
{
	m_rhi->WaitForIdle();
	static_cast<D3D12ResourceService&>(GetResourceService()).DrainCompletedResourceReleases();
}

void D3D12RenderHardwareInterface::SetSamplerTableHandle(RhiDescriptorTableHandle samplerTableHandle) noexcept
{
	static_cast<D3D12DescriptorService&>(GetDescriptorService()).SetSamplerTableHandle(samplerTableHandle);
}

D3D12_GPU_DESCRIPTOR_HANDLE D3D12RenderHardwareInterface::ResolveDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex) const noexcept
{
	const RhiGpuDescriptorHandle handle = static_cast<const D3D12DescriptorService&>(GetDescriptorService()).GetDescriptorTableGpuHandle(tableHandle, descriptorIndex);
	return D3D12_GPU_DESCRIPTOR_HANDLE{handle.Value};
}
