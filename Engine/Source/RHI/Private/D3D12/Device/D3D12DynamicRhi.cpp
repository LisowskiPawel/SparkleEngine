// Creates the D3D12 services, binding layouts and pipelines of one device.

#include "D3D12/Device/D3D12DynamicRhi.h"

#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Descriptors/D3D12DescriptorService.h"
#include "D3D12/Device/D3D12Capabilities.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"
#include "D3D12/RayTracing/D3D12RayTracingService.h"
#include "D3D12/Resources/D3D12ResourceService.h"
#include "D3D12/Resources/D3D12UploadService.h"
#include "D3D12/UI/D3D12ImGuiRendererBackend.h"
#include "Presentation/SwapChain.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Readback/RhiReadbackService.h"

D3D12DynamicRhi::D3D12DynamicRhi(
	D3D12Device& device,
	D3D12GpuMemoryAllocator& memoryAllocator,
	D3D12DescriptorHeaps& descriptorHeaps,
	SwapChain& swapChain,
	RhiCommandListExecutor& commandListExecutor) noexcept :
	m_device(device)
{
	const auto maximumFramesInFlight = swapChain.GetMaximumFramesInFlight();
	m_capabilities = BuildD3D12Capabilities(device, maximumFramesInFlight);

	auto descriptorService = std::make_unique<D3D12DescriptorService>(device, descriptorHeaps, m_capabilities);
	m_imguiRendererBackend = std::make_unique<D3D12ImGuiRendererBackend>(device, swapChain, *descriptorService);
	m_descriptorService = std::move(descriptorService);
	m_resourceService = std::make_unique<D3D12ResourceService>(memoryAllocator, m_capabilities);
	m_uploadService = std::make_unique<D3D12UploadService>(memoryAllocator);
	m_rayTracingService = std::make_unique<D3D12RayTracingService>(device, memoryAllocator, m_capabilities);
	m_presentationService = std::make_unique<RhiPresentationService>(swapChain, *m_descriptorService);
	m_readbackService = std::make_unique<RhiReadbackService>(commandListExecutor, memoryAllocator, m_capabilities);
}

std::unique_ptr<RhiBindingLayout> D3D12DynamicRhi::CreateBindingLayout(const RhiBindingLayoutDesc& desc)
{
	auto bindingLayout = CompileD3D12BindingLayout(m_device, desc);
	return bindingLayout;
}

std::unique_ptr<RhiPipeline> D3D12DynamicRhi::CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc)
{
	auto graphicsPipeline = std::make_unique<D3D12Pipeline>(m_device, desc);
	return graphicsPipeline;
}

std::unique_ptr<RhiPipeline> D3D12DynamicRhi::CreateComputePipeline(const RhiComputePipelineDesc& desc)
{
	auto computePipeline = std::make_unique<D3D12Pipeline>(m_device, desc);
	return computePipeline;
}

std::unique_ptr<RhiRayTracingPipeline> D3D12DynamicRhi::CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc)
{
	auto rayTracingPipeline = std::make_unique<D3D12RayTracingPipeline>(m_device, desc);
	return rayTracingPipeline;
}
